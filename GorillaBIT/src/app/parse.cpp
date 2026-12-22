#include "parse.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

const char* jfind(const char* p, const char* key) {
  if (!p) return nullptr;
  size_t n = strlen(key);
  while ((p = strchr(p, '"'))) {
    p++;
    if (!strncmp(p, key, n) && p[n] == '"') {
      const char* q = p + n + 1;
      while (*q == ' ' || *q == '\n' || *q == '\r' || *q == '\t') q++;
      if (*q == ':') { q++; while (*q == ' ' || *q == '\n' || *q == '\r' || *q == '\t') q++; return q; }
    }
    // salta la stringa intera, virgolette protette comprese
    while (*p && *p != '"') p += *p == '\\' && p[1] ? 2 : 1;
    if (!*p) return nullptr;
    p++;
  }
  return nullptr;
}
bool jnum(const char* p, const char* key, float& out) {
  const char* q = jfind(p, key);
  if (!q) return false;
  char* e;
  double v = strtod(q, &e);
  if (e == q) return false;
  out = (float)v;
  return true;
}
int jarr(const char* p, const char* key, float* out, int cap) {
  const char* q = jfind(p, key);
  if (!q || *q != '[') return 0;
  q++;
  int n = 0;
  while (*q && *q != ']' && n < cap) {
    while (*q == ' ' || *q == ',' || *q == '\n') q++;
    if (*q == ']') break;
    char* e;
    if (!strncmp(q, "null", 4)) { out[n++] = NAN; q += 4; continue; }
    double v = strtod(q, &e);
    if (e == q) break;
    out[n++] = (float)v;
    q = e;
  }
  return n;
}
bool jstr(const char* p, const char* key, char* out, int cap) {
  const char* q = jfind(p, key);
  if (!q || *q != '"') return false;
  q++;
  int n = 0;
  while (*q && *q != '"') {
    if (*q == '\\' && q[1]) q++;
    if (n >= cap - 1) return false;
    out[n++] = *q++;
  }
  out[n] = 0;
  return *q == '"';
}

// codici WMO usati da Open-Meteo
static const struct { uint8_t code; const char* desc; Icon ic; Sky sky; } WMO[] = {
  {0, "Sereno", I_SUN, W_SUN}, {1, "Quasi sereno", I_SUN, W_SUN}, {2, "Poco nuvoloso", I_PARTLY, W_CLOUDS}, {3, "Coperto", I_CLOUD, W_CLOUDS},
  {45, "Nebbia", I_FOG, W_FOG}, {48, "Nebbia gelata", I_FOG, W_FOG},
  {51, "Pioviggine", I_RAIN, W_RAIN}, {53, "Pioviggine", I_RAIN, W_RAIN}, {55, "Pioviggine fitta", I_RAIN, W_RAIN},
  {56, "Pioviggine gelata", I_RAIN, W_RAIN}, {57, "Pioviggine gelata", I_RAIN, W_RAIN},
  {61, "Pioggia leggera", I_RAIN, W_RAIN}, {63, "Pioggia", I_RAIN, W_RAIN}, {65, "Pioggia forte", I_RAIN, W_RAIN},
  {66, "Pioggia gelata", I_RAIN, W_RAIN}, {67, "Pioggia gelata", I_RAIN, W_RAIN},
  {71, "Neve leggera", I_SNOW, W_SNOW}, {73, "Neve", I_SNOW, W_SNOW}, {75, "Neve forte", I_SNOW, W_SNOW}, {77, "Nevischio", I_SNOW, W_SNOW},
  {80, "Rovesci leggeri", I_RAIN, W_RAIN}, {81, "Rovesci", I_RAIN, W_RAIN}, {82, "Rovesci forti", I_RAIN, W_RAIN},
  {85, "Rovesci di neve", I_SNOW, W_SNOW}, {86, "Rovesci di neve", I_SNOW, W_SNOW},
  {95, "Temporale", I_STORM, W_STORM}, {96, "Temporale e grandine", I_STORM, W_STORM}, {99, "Temporale e grandine", I_STORM, W_STORM}};
static int wmo(float code) {
  int c = isnan(code) ? 3 : (int)code;
  for (unsigned i = 0; i < sizeof(WMO) / sizeof(WMO[0]); i++) if (WMO[i].code == c) return i;
  return 3;
}
static int8_t r8(float v) { return isnan(v) ? 0 : (int8_t)lrintf(v < -99 ? -99 : v > 99 ? 99 : v); }

bool parseWeather(const char* json, int wd, Weather& out) {
  Weather w;
  const char* cur = jfind(json, "current");
  const char* hr = jfind(json, "hourly");
  const char* da = jfind(json, "daily");
  float now, code, day = 1, wind = 0;
  if (!cur || !hr || !da || !jnum(cur, "temperature_2m", now) || !jnum(cur, "weather_code", code)) return false;
  jnum(cur, "is_day", day);
  jnum(cur, "wind_speed_10m", wind);
  int k = wmo(code);
  w.now = r8(now);
  w.wind = (uint8_t)(wind > 250 ? 250 : wind + .5f);
  snprintf(w.desc, sizeof(w.desc), "%s", WMO[k].desc);
  w.sky = WMO[k].sky;
  w.veiled = WMO[k].code == 3 || day < .5f;
  if (w.sky == W_SUN && day < .5f) w.sky = W_NIGHT;

  float t[7], c[7], d[7];
  if (jarr(hr, "temperature_2m", t, 7) < 7 || jarr(hr, "weather_code", c, 7) < 7) return false;
  int nd = jarr(hr, "is_day", d, 7);
  const char* tm = jfind(hr, "time");                  // ["2026-12-22T10:00", ...
  if (!tm || *tm != '[') return false;
  const char* T = strchr(tm, 'T');
  int h0 = T ? atoi(T + 1) + 1 : 0;
  for (int i = 0; i < 6; i++) {
    w.hh[i] = (uint8_t)((h0 + i) % 24);
    w.ht[i] = r8(t[i + 1]);
    Icon ic = WMO[wmo(c[i + 1])].ic;
    if (i + 1 < nd && d[i + 1] < .5f) ic = ic == I_SUN ? I_MOON : ic == I_PARTLY ? I_CLOUD : ic;
    w.hi_[i] = ic;
  }
  float hi[4], lo[4], dc[4], pr[4];
  if (jarr(da, "temperature_2m_max", hi, 4) < 4 || jarr(da, "temperature_2m_min", lo, 4) < 4 || jarr(da, "weather_code", dc, 4) < 4) return false;
  w.lo = r8(lo[0]); w.hi = r8(hi[0]);
  w.rain = jarr(da, "precipitation_probability_max", pr, 4) > 0 && !isnan(pr[0]) ? (uint8_t)pr[0] : 0;
  for (int i = 0; i < 3; i++) w.day[i] = Weather::Day{r8(lo[i + 1]), r8(hi[i + 1]), WMO[wmo(dc[i + 1])].ic, (uint8_t)((wd + 1 + i) % 7)};
  w.ok = true;
  out = w;
  return true;
}

// codici di OpenWeather: vale la prima riga con codice <= di quello letto
static const struct { uint16_t code; const char* desc; Icon ic; Sky sky; } OWM[] = {
  {200, "Temporale", I_STORM, W_STORM}, {300, "Pioviggine", I_RAIN, W_RAIN}, {500, "Pioggia leggera", I_RAIN, W_RAIN}, {501, "Pioggia", I_RAIN, W_RAIN},
  {502, "Pioggia forte", I_RAIN, W_RAIN}, {511, "Pioggia gelata", I_RAIN, W_RAIN}, {520, "Rovesci leggeri", I_RAIN, W_RAIN}, {521, "Rovesci", I_RAIN, W_RAIN},
  {522, "Rovesci forti", I_RAIN, W_RAIN}, {600, "Neve leggera", I_SNOW, W_SNOW}, {601, "Neve", I_SNOW, W_SNOW}, {602, "Neve forte", I_SNOW, W_SNOW},
  {611, "Nevischio", I_SNOW, W_SNOW}, {615, "Pioggia e neve", I_SNOW, W_SNOW}, {620, "Rovesci di neve", I_SNOW, W_SNOW}, {701, "Foschia", I_FOG, W_FOG},
  {711, "Fumo", I_FOG, W_FOG}, {721, "Foschia", I_FOG, W_FOG}, {731, "Polvere", I_FOG, W_FOG}, {741, "Nebbia", I_FOG, W_FOG}, {751, "Polvere", I_FOG, W_FOG},
  {771, "Raffiche", I_CLOUD, W_CLOUDS}, {781, "Tromba d'aria", I_STORM, W_STORM}, {800, "Sereno", I_SUN, W_SUN}, {801, "Poco nuvoloso", I_PARTLY, W_CLOUDS},
  {802, "Nubi sparse", I_PARTLY, W_CLOUDS}, {803, "Nuvoloso", I_CLOUD, W_CLOUDS}, {804, "Coperto", I_CLOUD, W_CLOUDS}};
static uint8_t owm(float code) {
  uint8_t k = 23;
  for (unsigned i = 0; i < sizeof(OWM) / sizeof(OWM[0]); i++) if (OWM[i].code <= code) k = i;
  return code < 200 ? 23 : k;
}
static Icon owmIcon(uint8_t k, bool night) { Icon ic = OWM[k].ic; return !night ? ic : ic == I_SUN ? I_MOON : ic == I_PARTLY ? I_CLOUD : ic; }

bool parseOwNow(const char* json, Weather& out, int32_t& off, uint32_t& now) {
  Weather w;
  float t, id, v = 0, z = 0;
  char ic[8] = "";
  const char* we = jfind(json, "weather");
  const char* dt = jfind(json, "dt");
  if (!we || !dt || !jnum(we, "id", id) || !jnum(json, "temp", t)) return false;
  jstr(we, "icon", ic, sizeof(ic));
  jnum(json, "speed", v);
  jnum(json, "timezone", z);
  bool night = strchr(ic, 'n') != nullptr;
  int k = owm(id);
  now = (uint32_t)strtoul(dt, nullptr, 10);
  off = (int32_t)z;
  w.src = 1;
  w.now = w.lo = w.hi = r8(t);
  w.wind = (uint8_t)(v * 3.6f > 250 ? 250 : v * 3.6f + .5f);   // da m/s a km/h
  snprintf(w.desc, sizeof(w.desc), "%s", OWM[k].desc);
  w.sky = OWM[k].sky;
  w.veiled = OWM[k].code >= 803 || OWM[k].code == 771 || night;
  if (w.sky == W_SUN && night) w.sky = W_NIGHT;
  out = w;
  return now > 1000000;
}
void OwForecast::feed(const char* p, int len) {
  for (; len-- > 0; p++) {
    char c = *p;
    if (depth >= 2) { if (n < (int)sizeof(ob) - 1) ob[n++] = c; else big = true; }
    if (esc) { esc = false; continue; }
    if (str) { if (c == '\\') esc = true; else if (c == '"') str = false; continue; }
    if (c == '"') str = true;
    else if (c == '{') { if (++depth == 2) { n = 0; big = false; ob[n++] = c; } }
    else if (c == '}' && depth > 0) { if (--depth == 1) { ob[n] = 0; if (!big) item(); } }
  }
}
void OwForecast::item() {
  float t, lo, hi, id, pop = 0;
  char pod[4] = "d";
  const char* dt = jfind(ob, "dt");
  const char* we = jfind(ob, "weather");
  if (ni >= 40 || !dt || !we || !jnum(we, "id", id) || !jnum(ob, "temp", t)) return;   // e' la scheda della citta'
  if (!jnum(ob, "temp_min", lo)) lo = t;
  if (!jnum(ob, "temp_max", hi)) hi = t;
  jnum(ob, "pop", pop);
  jstr(ob, "pod", pod, sizeof(pod));
  it[ni++] = Item{(uint32_t)strtoul(dt, nullptr, 10), r8(t), r8(lo), r8(hi), owm(id), (uint8_t)(pop * 100 + .5f), pod[0] == 'n'};
}
bool OwForecast::finish(Weather& w, int32_t off, uint32_t now) const {
  uint32_t today = (now + off) / 86400;
  int col = 0, first = -1;
  bool rainSeen = false;
  struct { int lo = 127, hi = -127, best = 99; uint8_t k = 23; } d[4];
  for (int i = 0; i < ni; i++) {
    const Item& q = it[i];
    if (q.dt <= now) continue;
    if (first < 0) first = i;
    uint32_t loc = q.dt + off;
    int h = loc / 3600 % 24, g = (int)(loc / 86400 - today);
    if (col < 6) { w.ht[col] = q.t; w.hh[col] = (uint8_t)h; w.hi_[col] = owmIcon(q.k, q.night); col++; }
    if (g < 0 || g > 3) continue;
    if (q.lo < d[g].lo) d[g].lo = q.lo;
    if (q.hi > d[g].hi) d[g].hi = q.hi;
    if (abs(h - 13) < d[g].best) { d[g].best = abs(h - 13); d[g].k = q.k; }   // icona del primo pomeriggio
    if (!g) { rainSeen = true; if (q.pop > w.rain) w.rain = q.pop; }
  }
  if (col < 6 || d[3].hi < -120) return false;
  if (!rainSeen) w.rain = it[first].pop;       // tarda sera: vale la prossima previsione
  if (d[0].lo < w.lo) w.lo = d[0].lo;
  if (d[0].hi > w.hi && d[0].hi > -120) w.hi = d[0].hi;
  for (int i = 0; i < 3; i++) w.day[i] = Weather::Day{(int8_t)d[i + 1].lo, (int8_t)d[i + 1].hi, owmIcon(d[i + 1].k, false), (uint8_t)((today + 5 + i) % 7)};
  w.ok = true;
  return true;
}

bool parsePlace(const char* json, float& lat, float& lon) {
  const char* r = jfind(json, "results");
  return r && jnum(r, "latitude", lat) && jnum(r, "longitude", lon);
}
int parseFollowers(const char* json, int http, int32_t& count, char* user, int cap) {
  const char* q = jfind(json, "followers_count");
  if (http == 200 && q && *q >= '0' && *q <= '9') {
    count = (int32_t)strtol(q, nullptr, 10);
    if (!jstr(json, "username", user, cap)) user[0] = 0;
    return 0;
  }
  float code = 0;
  const char* e = jfind(json, "error");
  if (e && jnum(e, "code", code) && (int)code == 190) return 1;
  return 2;
}
uint32_t civilDay(int y, int m, int d) {
  y -= m <= 2;
  int era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  return (uint32_t)(era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468);
}
