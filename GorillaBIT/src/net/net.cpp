#if defined(ESP_PLATFORM)
#include "net.h"
#include <Arduino.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <time.h>
#include "../app/parse.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_ota_ops.h"
#include "page.h"

namespace net {

// ---------------- impostazioni ----------------
struct Config {
  char ssid[33] = "", pass[64] = "", city[24] = "Roma";
  float lat = 41.894f, lon = 12.483f;            // Roma; NAN = da cercare per nome
  char ow[48] = "";                              // chiave OpenWeather (facoltativa)
  char tk[2][420] = {"", ""};                    // token Instagram, uno per profilo
  uint32_t tkT[2] = {0, 0};                      // ultimo rinnovo (secondi dal 1970), 0 = da rinnovare
  bool flip = false;
};
static Config cfg;
static Preferences prefs;

static void saveConfig() {
  if (!prefs.begin("bit", false)) return;
  prefs.putString("ssid", cfg.ssid); prefs.putString("pass", cfg.pass); prefs.putString("city", cfg.city);
  prefs.putFloat("lat", cfg.lat); prefs.putFloat("lon", cfg.lon);
  prefs.putString("ow", cfg.ow);
  prefs.putString("tk0", cfg.tk[0]); prefs.putString("tk1", cfg.tk[1]);
  prefs.putUInt("tt0", cfg.tkT[0]); prefs.putUInt("tt1", cfg.tkT[1]);
  prefs.putBool("flip", cfg.flip);
  prefs.end();
}

// ---------------- dati condivisi con lo schermo ----------------
static SemaphoreHandle_t mtx;
static struct Shared {
  Status st;
  Setup setup;
  Weather w;
  bool newW = false, saved = false, closed = false;
  int32_t count[2] = {0, 0};
  bool newC[2] = {false, false};
  bool flipNew = false, flip = false;
} sh;
static volatile bool s_want = false, s_stop = false, s_stopped = false;
struct Lock { Lock() { xSemaphoreTake(mtx, portMAX_DELAY); } ~Lock() { xSemaphoreGive(mtx); } };

static void link(int i, LinkState s) { Lock l; sh.st.link[i] = s; }

void load(App& app, bool& flip) {
  mtx = xSemaphoreCreateMutex();
  if (prefs.begin("bit", true)) {
    prefs.getString("ssid", cfg.ssid, sizeof(cfg.ssid));
    prefs.getString("pass", cfg.pass, sizeof(cfg.pass));
    if (prefs.isKey("city")) prefs.getString("city", cfg.city, sizeof(cfg.city));
    cfg.lat = prefs.getFloat("lat", cfg.lat); cfg.lon = prefs.getFloat("lon", cfg.lon);
    prefs.getString("ow", cfg.ow, sizeof(cfg.ow));
    prefs.getString("tk0", cfg.tk[0], sizeof(cfg.tk[0])); prefs.getString("tk1", cfg.tk[1], sizeof(cfg.tk[1]));
    cfg.tkT[0] = prefs.getUInt("tt0", 0); cfg.tkT[1] = prefs.getUInt("tt1", 0);
    cfg.flip = prefs.getBool("flip", false);
    for (int i = 0; i < 2; i++) {
      Followers f;
      const char* k = i ? "f1" : "f0";
      if (cfg.tk[i][0] && prefs.getBytesLength(k) == sizeof(f)) { prefs.getBytes(k, &f, sizeof(f)); app.restoreFollowers(i, f); }
    }
    prefs.end();
  }
  flip = cfg.flip;
  strcpy(sh.st.city, cfg.city);
  sh.st.net = cfg.ssid[0] ? N_CONNECTING : N_NOWIFI;
  for (int i = 0; i < 2; i++) sh.st.link[i] = cfg.tk[i][0] ? L_WAIT : L_NONE;
  sh.st.owm = cfg.ow[0] ? L_WAIT : L_NONE;
  app.status = sh.st;
}
void saveFlip(bool flip) {
  cfg.flip = flip;
  if (prefs.begin("bit", false)) { prefs.putBool("flip", flip); prefs.end(); }
}
void saveFollowers(const App& app) {
  if (!prefs.begin("bit", false)) return;
  for (int i = 0; i < 2; i++) if (app.fol[i].ok) prefs.putBytes(i ? "f1" : "f0", &app.fol[i], sizeof(Followers));
  prefs.end();
}

LocalTime localTime() {
  LocalTime lt;
  time_t t = time(nullptr);
  if (t < 1700000000) return lt;                 // ora non ancora ricevuta
  struct tm q;
  localtime_r(&t, &q);
  lt.ok = true; lt.h = q.tm_hour; lt.m = q.tm_min; lt.s = q.tm_sec; lt.wd = q.tm_wday;
  lt.day = civilDay(q.tm_year + 1900, q.tm_mon + 1, q.tm_mday);
  return lt;
}

void sync(App& app) {
  Lock l;
  app.status = sh.st;
  app.setup = sh.setup;
  if (sh.newW) { app.setWeather(sh.w); sh.newW = false; }
  for (int i = 0; i < 2; i++) if (sh.newC[i]) { app.setCount(i, sh.count[i]); sh.newC[i] = false; }
  if (sh.saved) { sh.saved = false; app.setupSaved(); }
  if (sh.closed) { sh.closed = false; app.setupClosed(); }
  if (sh.flipNew) { sh.flipNew = false; app.flipWanted = sh.flip; }
  s_want = app.wantSetup;                        // per ultimo: una pagina appena salvata non si riapre
}

// ---------------- richieste HTTPS (certificati verificati con l'elenco incluso nel core) ----------------
static char body[5200];
// con sink la risposta non si conserva: passa un pezzo alla volta
static int httpGet(const char* url, OwForecast* sink = nullptr) {
  esp_http_client_config_t c;
  memset(&c, 0, sizeof(c));
  c.url = url;
  c.crt_bundle_attach = esp_crt_bundle_attach;
  c.timeout_ms = 12000;
  c.buffer_size = 1024;
  c.buffer_size_tx = 1024;
  c.user_agent = "GorillaBIT/" BIT_VERSION;
  esp_http_client_handle_t h = esp_http_client_init(&c);
  if (!h) return -1;
  int status = -1, n = 0;
  if (esp_http_client_open(h, 0) == ESP_OK && esp_http_client_fetch_headers(h) >= 0) {
    status = esp_http_client_get_status_code(h);
    while (n < (int)sizeof(body) - 1) {
      int r = esp_http_client_read(h, body + n, sink ? 512 : (int)sizeof(body) - 1 - n);
      if (r <= 0) break;
      if (sink) sink->feed(body, r); else n += r;
    }
  }
  body[n] = 0;
  esp_http_client_close(h);
  esp_http_client_cleanup(h);
  return status;
}
static void urlEncode(const char* s, char* out, int cap) {
  int n = 0;
  for (; *s && n < cap - 4; s++) {
    uint8_t c = (uint8_t)*s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out[n++] = c;
    else n += sprintf(out + n, "%%%02X", c);
  }
  out[n] = 0;
}

static bool findCity() {
  char q[80], url[240];
  float la, lo;
  urlEncode(cfg.city, q, sizeof(q));
  if (cfg.ow[0]) {
    snprintf(url, sizeof(url), "https://api.openweathermap.org/geo/1.0/direct?q=%s&limit=1&appid=%s", q, cfg.ow);
    if (httpGet(url) == 200 && jnum(body, "lat", la) && jnum(body, "lon", lo)) { cfg.lat = la; cfg.lon = lo; saveConfig(); return true; }
  }
  snprintf(url, sizeof(url), "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=1&language=it&format=json", q);
  if (httpGet(url) != 200 || !parsePlace(body, la, lo)) { Serial.println("citta' non trovata"); return false; }
  cfg.lat = la; cfg.lon = lo;
  saveConfig();
  return true;
}
static void putWeather(const Weather& w) { Lock l; sh.w = w; sh.newW = true; }

// OpenWeather, se c'e' una chiave: 1 letto, 0 riprovare, -1 chiave non valida (o non ancora attiva)
static int readOpenWeather() {
  char url[200];
  Weather w;
  int32_t off = 0;
  uint32_t now = 0;
  snprintf(url, sizeof(url), "https://api.openweathermap.org/data/2.5/weather?lat=%.3f&lon=%.3f&units=metric&appid=%s", cfg.lat, cfg.lon, cfg.ow);
  int s = httpGet(url);
  if (s == 401 || s == 403) return -1;
  if (s != 200 || !parseOwNow(body, w, off, now)) { Serial.printf("OpenWeather: errore %d\n", s); return 0; }
  snprintf(url, sizeof(url), "https://api.openweathermap.org/data/2.5/forecast?lat=%.3f&lon=%.3f&units=metric&appid=%s", cfg.lat, cfg.lon, cfg.ow);
  static OwForecast f;
  f = OwForecast();
  s = httpGet(url, &f);
  if (s != 200 || !f.finish(w, off, now)) { Serial.printf("OpenWeather, previsioni: errore %d\n", s); return 0; }
  // il servizio da' solo le ore che mancano: minima e massima di oggi si ricordano
  static uint32_t day = 0;
  static int8_t lo, hi;
  uint32_t d = (now + off) / 86400;
  if (d != day) { day = d; lo = w.lo; hi = w.hi; }
  if (w.lo < lo) lo = w.lo;
  if (w.hi > hi) hi = w.hi;
  w.lo = lo; w.hi = hi;
  putWeather(w);
  return 1;
}
static bool readWeather() {
  if (isnan(cfg.lat) && !findCity()) return false;
  if (cfg.ow[0]) {
    int r = readOpenWeather();
    { Lock l; sh.st.owm = r > 0 ? L_OK : r < 0 ? L_EXPIRED : L_ERROR; }
    if (r >= 0) return r > 0;
    Serial.println("chiave OpenWeather non accettata: uso Open-Meteo");
  }
  static char url[420];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.3f&longitude=%.3f&current=temperature_2m,weather_code,is_day,wind_speed_10m"
           "&hourly=temperature_2m,weather_code,is_day&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
           "&timezone=auto&forecast_days=4&forecast_hours=7", cfg.lat, cfg.lon);
  int s = httpGet(url);
  LocalTime lt = localTime();
  Weather w;
  if (s != 200 || !lt.ok || !parseWeather(body, lt.wd, w)) { Serial.printf("meteo: errore %d\n", s); return false; }
  putWeather(w);
  return true;
}
static bool readFollowers(int i) {
  static char url[560];
  uint32_t now = (uint32_t)time(nullptr);
  // rinnovo dell'accesso: dura 60 giorni, si rifa' ogni settimana
  if (localTime().ok && now - cfg.tkT[i] > TOKEN_DAYS * 86400u) {
    snprintf(url, sizeof(url), "https://graph.instagram.com/refresh_access_token?grant_type=ig_refresh_token&access_token=%s", cfg.tk[i]);
    static char fresh[420];
    int s = httpGet(url);
    if (s == 200 && jstr(body, "access_token", fresh, sizeof(fresh)) && fresh[0]) strcpy(cfg.tk[i], fresh);
    else Serial.printf("rinnovo accesso %d: risposta %d, riprovo domani\n", i, s);   // un token nuovo di giornata non si rinnova ancora
    cfg.tkT[i] = s == 200 ? now : now - (TOKEN_DAYS - 1) * 86400u;
    saveConfig();
  }
  snprintf(url, sizeof(url), IG_API "/me?fields=username,followers_count&access_token=%s", cfg.tk[i]);
  int s = httpGet(url);
  int32_t n = 0;
  char user[40];
  int r = parseFollowers(body, s, n, user, sizeof(user));
  if (r) { Serial.printf("follower %d: risposta %d\n", i, s); link(i, r == 1 ? L_EXPIRED : L_ERROR); return false; }
  Serial.printf("follower %s: %ld\n", user, (long)n);
  Lock l;
  sh.st.link[i] = L_OK; sh.count[i] = n; sh.newC[i] = true;
  return true;
}

// ---------------- pagina di configurazione ----------------
static WebServer* web = nullptr;
static DNSServer* dns = nullptr;
static String nets;
static bool s_ap = false, s_apply = false;
static uint32_t applyT = 0;
static int wrong = 0;
static char s_code[8] = "";

static String esc(const char* s) {
  String o;
  for (; *s; s++) {
    if (*s == '&') o += "&amp;"; else if (*s == '<') o += "&lt;"; else if (*s == '>') o += "&gt;"; else if (*s == '"') o += "&quot;"; else o += *s;
  }
  return o;
}
// sulla rete di casa serve il codice scritto sullo schermo; sulla rete di BIT basta averne la password
static bool allowed() {
  if (s_ap) return true;
  if (web->arg("k") == s_code) return true;
  if (web->hasArg("k")) wrong++;
  return false;
}
static void handleRoot() {
  web->sendHeader("Cache-Control", "no-store");
  if (!allowed()) { web->send(200, "text/html; charset=utf-8", String(PAGE_HEAD) + PAGE_CODE); return; }
  String p = PAGE_FORM;
  p.replace("@K@", s_code);
  p.replace("@SSID@", esc(cfg.ssid));
  p.replace("@RETI@", nets);
  p.replace("@PASS@", cfg.pass[0] ? "già salvata" : "");
  p.replace("@CITY@", esc(cfg.city));
  p.replace("@FLIP@", cfg.flip ? "checked" : "");
  Status st;
  { Lock l; st = sh.st; }
  for (int i = 0; i < 2; i++) {
    const char* t = "non collegato"; const char* c = "";
    if (st.link[i] == L_OK) { t = "collegato"; c = "ok"; }
    if (st.link[i] == L_WAIT) t = "salvato, da verificare";
    if (st.link[i] == L_EXPIRED) { t = "accesso scaduto: serve un token nuovo"; c = "no"; }
    if (st.link[i] == L_ERROR) { t = "Instagram non risponde"; c = "no"; }
    p.replace(i ? "@S1@" : "@S0@", t);
    p.replace(i ? "@C1@" : "@C0@", c);
  }
  p.replace("@CO@", st.owm == L_OK ? "ok" : st.owm == L_EXPIRED ? "no" : "");
  p.replace("@SO@", !cfg.ow[0] ? "facoltativa: senza, uso Open-Meteo" : st.owm == L_OK ? "attiva" : st.owm == L_EXPIRED ? "non accettata: se è nuova, si attiva entro un paio d'ore" : "salvata, da verificare");
  web->send(200, "text/html; charset=utf-8", String(PAGE_HEAD) + p);
}
static void copyArg(const char* name, char* dst, size_t cap, bool keepEmpty) {
  String v = web->arg(name);
  v.trim();
  if (v.length() && v.length() < cap) strcpy(dst, v.c_str());
  else if (!v.length() && !keepEmpty) dst[0] = 0;
}
static void handleSave() {
  if (!allowed()) { web->send(403, "text/plain; charset=utf-8", "Codice sbagliato"); return; }
  char oldS[33], oldC[24];
  strcpy(oldS, cfg.ssid); strcpy(oldC, cfg.city);
  copyArg("ssid", cfg.ssid, sizeof(cfg.ssid), true);
  String pw = web->arg("pass");                 // la password puo' contenere spazi: non si tocca
  if (pw.length() && pw.length() < sizeof(cfg.pass)) strcpy(cfg.pass, pw.c_str());
  else if (strcmp(oldS, cfg.ssid)) cfg.pass[0] = 0;   // rete diversa e senza password: aperta
  copyArg("city", cfg.city, sizeof(cfg.city), true);
  if (strcmp(oldC, cfg.city)) cfg.lat = cfg.lon = NAN;
  for (int i = 0; i < 2; i++) {
    const char* nm = i ? "t1" : "t0";
    if (web->arg(nm).length()) { copyArg(nm, cfg.tk[i], sizeof(cfg.tk[i]), true); cfg.tkT[i] = 0; link(i, L_WAIT); }
  }
  if (web->arg("ow").length()) { copyArg("ow", cfg.ow, sizeof(cfg.ow), true); Lock l; sh.st.owm = L_WAIT; }
  if (web->hasArg("owx")) { cfg.ow[0] = 0; Lock l; sh.st.owm = L_NONE; }
  bool flip = web->hasArg("flip");
  if (flip != cfg.flip) { Lock l; sh.flip = true; sh.flipNew = true; }
  saveConfig();
  { Lock l; strcpy(sh.st.city, cfg.city); }
  web->sendHeader("Cache-Control", "no-store");
  web->send(200, "text/html; charset=utf-8", String(PAGE_HEAD) + PAGE_SAVED);
  s_apply = true; applyT = millis() + 1200;
}
// il secondo firmware va nell'altra meta' della memoria; quello in uso resta il predefinito
static bool upOk = false;
static void handleUpload() {
  HTTPUpload& u = web->upload();
  if (u.status == UPLOAD_FILE_START) {
    upOk = allowed() && Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH);
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (upOk && Update.write(u.buf, u.currentSize) != u.currentSize) { upOk = false; Update.abort(); }
  } else if (u.status == UPLOAD_FILE_END) {
    upOk = upOk && Update.end(true);
    esp_ota_set_boot_partition(esp_ota_get_running_partition());
  } else if (u.status == UPLOAD_FILE_ABORTED) { Update.abort(); upOk = false; }
}
static void handleUploaded() {
  if (upOk) web->send(200, "text/plain; charset=utf-8", "Caricato. Per usarlo: RESET, poi BOOT mentre vedi il logo.");
  else web->send(200, "text/plain; charset=utf-8", String("Non riuscito: ") + (allowed() ? Update.errorString() : "codice sbagliato") + ". Controlla che sia il file .bin giusto e che i due firmware usino lo schema \"Minimal SPIFFS\".");
}

static void openSetup() {
  Setup s;
  wrong = 0; s_apply = false;
  snprintf(s_code, sizeof(s_code), "%04u", (unsigned)(esp_random() % 10000));
  s_ap = WiFi.status() != WL_CONNECTED;
  nets = "";
  if (s_ap) {
    WiFi.disconnect();
    WiFi.mode(WIFI_AP_STA);
    int n = WiFi.scanNetworks();
    for (int i = 0; i < n && i < 15; i++) if (WiFi.SSID(i).length()) nets += "<option value=\"" + esc(WiFi.SSID(i).c_str()) + "\">";
    WiFi.scanDelete();
    uint8_t mac[6];
    WiFi.macAddress(mac);
    snprintf(s.ssid, sizeof(s.ssid), "GorillaBIT-%02X%02X", mac[4], mac[5]);
    snprintf(s.pass, sizeof(s.pass), "%08u", (unsigned)(esp_random() % 100000000));
    WiFi.softAP(s.ssid, s.pass);
    delay(200);
    dns = new DNSServer();
    dns->start(53, "*", WiFi.softAPIP());
    strcpy(s.url, "http://192.168.4.1");
  } else snprintf(s.url, sizeof(s.url), "http://%s", WiFi.localIP().toString().c_str());
  strcpy(s.code, s_code);
  web = new WebServer(80);
  web->on("/", HTTP_GET, handleRoot);
  web->on("/salva", HTTP_POST, handleSave);
  web->on("/firmware", HTTP_POST, handleUploaded, handleUpload);
  web->onNotFound([] {                             // cosi' il telefono apre la pagina da solo
    web->sendHeader("Location", s_ap ? "http://192.168.4.1/" : "/");
    web->send(302, "text/plain", "");
  });
  web->begin();
  s.ap = s_ap; s.on = true;
  Lock l;
  sh.setup = s;
}
static void closeSetup() {
  if (web) { web->stop(); delete web; web = nullptr; }
  if (dns) { dns->stop(); delete dns; dns = nullptr; }
  nets = "";
  if (s_ap) { WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); }
  Lock l;
  sh.setup = Setup();
}

// ---------------- ciclo della rete ----------------
static void task(void*) {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("GorillaBIT");
  uint32_t tryT = 0, nextW = 0, nextF[2] = {0, 0};
  bool trying = false, online = false, clock = false;
  auto due = [](uint32_t t) { return (int32_t)(millis() - t) >= 0; };
  for (;;) {
    if (s_stop) { if (web) closeSetup(); WiFi.disconnect(true); WiFi.mode(WIFI_OFF); s_stopped = true; vTaskSuspend(nullptr); }
    // configurazione aperta: si serve solo la pagina
    if (s_want || web) {
      if (!web) openSetup();
      if (dns) dns->processNextRequest();
      web->handleClient();
      bool done = s_apply && due(applyT);
      if (!s_want || done || wrong >= 5) {
        closeSetup();
        trying = online = false;
        nextW = nextF[0] = nextF[1] = millis();
        Lock l;
        sh.st.net = cfg.ssid[0] ? N_CONNECTING : N_NOWIFI;
        if (done) { sh.saved = true; s_apply = false; s_want = false; }
        else if (wrong >= 5) { sh.closed = true; s_want = false; }   // troppi codici sbagliati
      }
      vTaskDelay(pdMS_TO_TICKS(4));
      continue;
    }
    if (!cfg.ssid[0]) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }
    if (WiFi.status() != WL_CONNECTED) {
      online = false;
      if (!trying || millis() - tryT > 30000) {
        if (trying) WiFi.disconnect();
        WiFi.begin(cfg.ssid, cfg.pass[0] ? cfg.pass : nullptr);
        Lock l;
        if (!trying) sh.st.net = N_CONNECTING;
        trying = true; tryT = millis();
      } else if (millis() - tryT > 20000) { Lock l; sh.st.net = N_LOST; }
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    if (!online) {
      online = true; tryT = millis();
      if (!clock) { configTzTime(TZ_ROME, "pool.ntp.org", "time.google.com"); clock = true; }
      Lock l;
      sh.st.net = N_ONLINE;
    }
    if (!localTime().ok) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }   // i giorni si contano con l'ora giusta
    if (due(nextW)) nextW = millis() + (readWeather() ? WEATHER_MIN * 60000u : 60000u);
    for (int i = 0; i < 2 && !s_want; i++)
      if (cfg.tk[i][0] && due(nextF[i])) nextF[i] = millis() + (readFollowers(i) ? FOLLOW_MIN * 60000u : 120000u);
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}
void begin() { xTaskCreatePinnedToCore(task, "net", 10240, nullptr, 1, nullptr, 0); }
void stop() {
  s_want = false; s_stop = true;
  for (int i = 0; i < 80 && !s_stopped; i++) delay(10);
}

}  // namespace net
#endif
