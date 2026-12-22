// Prove del carattere di BIT sul PC: tasto, tocco, pagine, sonno, saluti, pausa, follower, dati della rete.
// Compilazione: sh build.sh      Uso: ./bit_test
#include <stdio.h>
#include <math.h>
#include <string>
#include "../../GorillaBIT/src/app/app.h"
#include "../../GorillaBIT/src/app/parse.h"

static int fails = 0;
static void check(bool ok, const char* what) { printf("%s  %s\n", ok ? "ok   " : "ERRORE", what); if (!ok) fails++; }

// una scheda simulata: tempo, tasto vero (con i rimbalzi filtrati), orologio
struct Sim {
  App a;
  BootButton b;
  Canvas* c;
  uint32_t t;
  int day, h, m, s = 0;      // 0 = domenica
  uint32_t date = 20800;
  float ms = 0;
  bool clock = true, down = false;
  Sim(int wd = 2, int hh = 15, int mm = 0, uint32_t t0 = 1000, bool wifi = true) : c(new Canvas), t(t0), day(wd), h(hh), m(mm) {
    a.status.net = wifi ? N_ONLINE : N_NOWIFI;
    a.begin(t, 12345, false);
    setClock();
  }
  void setClock() { LocalTime lt; lt.ok = clock; lt.h = h; lt.m = m; lt.s = s; lt.wd = day; lt.day = date; a.setTime(lt); }
  void frame(int dt = 33) {
    t += dt; ms += dt;
    while (ms >= 1000) { ms -= 1000; if (++s == 60) { s = 0; if (++m == 60) { m = 0; if (++h == 24) { h = 0; day = (day + 1) % 7; date++; } } } }
    setClock();
    for (int k = 0; k < 2; k++) { int ev = b.feed(down, t - (1 - k) * 15); if (ev) a.bootEvent(ev); }
    a.bootState(b.pressed(), b.busy(t), b.progress(t));
    a.step(t);
  }
  void run(float secs, int dt = 33) { for (float x = 0; x < secs; x += dt * .001f) frame(dt); }
  void press(int n = 1) { for (int i = 0; i < n; i++) { down = true; run(.09f); down = false; run(.12f); } }
  void tap() { a.touchDown(160, 120); run(.1f); a.touchUp(); run(.1f); }
  void ready() { run(8.5f); }     // logo e saluto passati
};

static const char* WX =
  "{\"latitude\":41.875,\"longitude\":12.5,\"utc_offset_seconds\":3600,\"timezone\":\"Europe/Rome\",\"current_units\":{\"time\":\"iso8601\",\"temperature_2m\":\"°C\",\"weather_code\":\"wmo code\"},"
  "\"current\":{\"time\":\"2026-12-22T22:45\",\"interval\":900,\"temperature_2m\":-0.6,\"weather_code\":61,\"is_day\":0,\"wind_speed_10m\":14.4},"
  "\"hourly_units\":{\"time\":\"iso8601\",\"temperature_2m\":\"°C\"},\"hourly\":{\"time\":[\"2026-12-22T22:00\",\"2026-12-22T23:00\",\"2026-12-23T00:00\",\"2026-12-23T01:00\",\"2026-12-23T02:00\",\"2026-12-23T03:00\",\"2026-12-23T04:00\"],"
  "\"temperature_2m\":[9.1,8.6,8.4,null,-2.5,7,6.6],\"weather_code\":[61,61,3,2,0,71,95],\"is_day\":[0,0,0,0,0,0,0]},"
  "\"daily_units\":{\"time\":\"iso8601\"},\"daily\":{\"time\":[\"2026-12-22\",\"2026-12-23\",\"2026-12-24\",\"2026-12-25\"],\"weather_code\":[61,3,0,73],\"temperature_2m_max\":[14.2,13.5,15.6,3.1],\"temperature_2m_min\":[7.7,5.2,4.4,-1.6],\"precipitation_probability_max\":[83,20,null,64]}}";

int main() {
  printf("-- tasto e pagine\n");
  { Sim q; check(q.a.splash(), "all'accensione si vede il logo"); q.run(3); check(!q.a.splash() && q.a.ex == X_FELICE, "poi saluta contento"); q.ready();
    int e0 = q.a.ex; q.press(); q.run(.8f); check(q.a.ex == (e0 + 1) % NEXPR && q.a.page == 0, "una pressione: espressione successiva");
    bool all = true; for (int i = 0; i < NEXPR; i++) { int e = q.a.ex; q.press(); q.run(.8f); all &= q.a.ex == (e + 1) % NEXPR; } check(all, "si scorrono tutte e 15");
    int e1 = q.a.ex; q.press(2); q.run(.6f); check(q.a.page == 1 && q.a.ex == e1, "due pressioni: meteo, senza cambiare espressione");
    q.press(); q.run(.6f); check(q.a.page == 1 && q.a.sub[1] == 1, "una pressione sul meteo: prossime ore"); q.press(); q.run(.6f); q.press(); q.run(.6f); check(q.a.sub[1] == 0, "dopo i giorni torna ad adesso");
    q.press(2); q.run(.6f); check(q.a.page == 2, "due pressioni: follower"); q.press(2); q.run(.6f); check(q.a.page == 0, "due pressioni: di nuovo la faccina"); }
  { Sim q; q.ready(); q.down = true; q.run(1.5f); q.down = false; q.run(1); check(!q.a.offWanted, "BOOT lasciato prima dei 3 secondi: resta acceso");
    q.down = true; q.run(3.2f); check(!q.a.offWanted && q.a.ex == X_DORME, "BOOT per 3 secondi: si addormenta..."); q.run(1.5f); check(q.a.offWanted == 1, "...e poi si spegne"); }
  { Sim q; q.run(1); q.press(); check(!q.a.switchWanted, "BOOT durante il logo senza altro firmware: niente");
    App a; a.begin(0, 1, true); a.step(1000); a.bootState(true, true, 0); check(a.switchWanted, "BOOT durante il logo con l'altro firmware: cambia");
    App d; d.begin(0, 1, true); d.step(3000); d.bootState(true, true, 0); check(!d.switchWanted, "BOOT dopo il logo: non cambia firmware"); }

  printf("-- tocco\n");
  { Sim q; q.ready(); q.tap(); q.run(.4f); check(q.a.ex == X_SORPRESO, "un tocco: sorpreso"); for (int i = 0; i < 3; i++) q.tap(); q.run(.4f); check(q.a.ex == X_ARRABBIATO, "quattro tocchi: arrabbiato"); for (int i = 0; i < 3; i++) q.tap(); q.run(.4f); check(q.a.ex == X_STORDITO, "sette tocchi: stordito"); }
  { Sim q; q.ready(); q.a.touchDown(80, 120); for (int i = 0; i < 12; i++) { q.a.touchMove(80 + (i % 2 ? 0 : 40), 120); q.frame(); } q.run(.3f); check(q.a.ex == X_INNAMORATO, "carezza: innamorato");
    for (int i = 0; i < 40; i++) { q.a.touchMove(80 + (i % 2 ? 0 : 40), 120); q.frame(); } q.run(.3f); check(q.a.ex == X_TIMIDO, "carezza lunga: timido"); q.a.touchUp(); q.run(.2f); check(q.a.ex == X_TIMIDO, "togliendo il dito non si spaventa"); }
  { Sim q; q.ready(); q.a.touchDown(160, 120); for (int i = 0; i < 70; i++) { q.a.touchMove(160 + i % 3, 120); q.frame(); } check(q.a.wantSetup, "dito fermo 2 secondi (anche se il pannello trema): impostazioni");
    q.a.touchUp(); q.a.setup.on = true; q.press(); q.run(.5f); check(q.a.flipWanted && q.a.wantSetup, "nelle impostazioni BOOT capovolge lo schermo"); q.press(2); q.run(.5f); check(!q.a.wantSetup, "due volte: si esce"); }
  { Sim q(2, 15, 0, 1000, false); q.run(5); check(!strcmp(q.a.message(), "Ciao! Mi serve il Wi-Fi"), "senza Wi-Fi lo dice"); q.run(4); check(q.a.wantSetup, "e apre da solo la configurazione"); }

  printf("-- sonno, saluti, lavoro\n");
  { Sim q(6, 15); q.ready(); q.run(60 * 9); check(q.a.asleep == App::AWAKE, "sabato: dopo 9 minuti da solo e' sveglio"); q.run(90); check(q.a.asleep == App::NAP && q.a.ex == X_DORME, "dopo 10 si addormenta"); q.run(1); q.tap(); q.run(.6f); check(q.a.asleep == App::AWAKE && q.a.ex != X_DORME, "un tocco lo sveglia"); }
  { Sim q(6, 15); q.ready(); q.run(60 * 10.6f); bool nap = q.a.asleep == App::NAP; q.run(60 * 5.5f); check(nap && q.a.asleep == App::AWAKE, "il pisolino dura 5 minuti"); }
  { Sim q(2, 22, 50); q.ready(); q.run(60 * 8); check(q.a.bright > .9f, "alle 22:58 luce piena"); q.run(60 * 5); check(q.a.asleep == App::NIGHT && q.a.bright < .1f, "dopo le 23 dorme con lo schermo basso");
    q.tap(); q.run(3); check(q.a.asleep == App::AWAKE && q.a.bright > .9f, "di notte un tocco lo sveglia"); q.run(75); check(q.a.asleep == App::NIGHT && q.a.bright < .15f, "dopo un minuto torna a dormire");
    Weather w; parseWeather(WX, 2, w); w.now = 14; q.a.setWeather(w);
    q.a.restoreFollowers(0, Followers()); q.a.setCount(0, 1248); q.a.setCount(0, 1251); q.run(2); check(q.a.asleep == App::NIGHT, "di notte un follower non lo sveglia");
    q.run(60 * 60 * 7.92f, 100); int e = q.a.ex; check(q.a.asleep == App::AWAKE && q.a.bright > .9f && e != X_DORME, "alle 7 si sveglia");
    q.run(60 * 9, 100); q.tap(); q.run(1.2f); check(q.a.ex == X_NORMALE && !strcmp(q.a.message(), "14° e pioggia: ombrello!"), "buongiorno con la faccia normale e il meteo");
    q.run(6); check(q.a.ex == X_FESTA && !strcmp(q.a.message(), "Stanotte +3 wired.velvet"), "poi racconta i follower della notte"); q.run(20); q.tap(); q.run(1); check(q.a.ex == X_SORPRESO, "il buongiorno si dice una volta sola"); }
  { Sim q(3, 9, 0); q.ready(); bool c = false; for (int i = 0; i < 60 * 49; i++) { q.run(1, 100); c |= q.a.ex == X_CAFFE; } check(!c, "prima di 50 minuti niente pausa"); for (int i = 0; i < 120; i++) { q.run(1, 100); if (q.a.ex == X_CAFFE) { c = true; break; } } check(c && !strcmp(q.a.message(), "Pausa? 50 minuti di lavoro"), "dopo 50 minuti di lavoro propone il caffe'"); }
  { Sim q(0, 9, 0); q.ready(); bool c = false; for (int i = 0; i < 60 * 70; i++) { q.run(1, 100); c |= q.a.ex == X_CAFFE; } check(!c, "di domenica niente pause"); }
  { Sim q(3, 10); q.ready(); int seen[NEXPR] = {}; for (int i = 0; i < 60 * 60 * 3; i++) { q.run(1, 100); if (i % 400 == 0) q.tap(); seen[q.a.ex]++; } printf("    tre ore di lavoro, secondi per espressione:"); for (int i = 0; i < NEXPR; i++) if (seen[i]) printf(" %s %d", EXPR[i].name, seen[i]); printf("\n"); check(seen[X_CONCENTRATO] > 200 && seen[X_NORMALE] > 1000 && seen[X_FELICE] && seen[X_MUSICA] && seen[X_OCCHIOLINO], "da solo cambia umore e nelle ore di lavoro si concentra"); }

  printf("-- follower\n");
  { Sim q; q.ready(); q.a.setCount(1, 386); q.run(.5f); check(q.a.ex != X_FESTA && q.a.saveFollowers, "la prima lettura non fa festa"); q.a.setCount(1, 387); q.run(.5f); check(q.a.ex == X_FESTA && !strcmp(q.a.message(), "gorillalab: siamo 387!") && q.a.led.r > 100, "+1: festa, messaggio e LED");
    q.run(6); check(q.a.ex != X_FESTA && q.a.led.r < 5, "poi torna normale"); q.a.setCount(1, 386); q.run(.5f); check(q.a.ex == X_TRISTE, "-1: triste"); q.run(6);
    q.press(2); q.run(.6f); q.a.setCount(0, 1000); q.a.setCount(0, 1002); q.run(1); check(q.a.page == 0 && q.a.ex == X_FESTA && !strcmp(q.a.message(), "wired.velvet +2: siamo 1.002!"), "dal meteo passa alla faccina per la festa"); q.run(6); check(q.a.page == 1, "e poi torna al meteo");
    q.press(2); q.run(.6f); q.a.setCount(0, 1003); q.run(1); check(q.a.page == 2, "sulla pagina dei follower resta li'"); }
  { Followers f; f.update(100, 1000); f.update(103, 1000); f.update(104, 1001); check(f.week[5] == 3 && f.week[6] == 1 && f.sum() == 4, "la settimana scorre col giorno"); f.update(110, 1004); check(f.week[2] == 3 && f.week[3] == 1 && f.week[6] == 6, "anche saltando dei giorni"); f.update(111, 1040); check(f.week[6] == 1 && f.sum() == 1, "dopo un mese spento riparte da capo"); f.roll(1039); check(f.day == 1040, "l'orologio che torna indietro non rovina lo storico");
    int32_t from; check(milestone(386, from) == 400 && milestone(400, from) == 500 && milestone(1248, from) == 1250 && milestone(5200, from) == 6000 && from == 5000, "traguardi"); char b[16]; fmtDots(1234567, b); check(!strcmp(b, "1.234.567"), "punti delle migliaia"); }

  printf("-- dati della rete\n");
  { Weather w; check(parseWeather(WX, 2, w), "risposta del meteo letta");
    check(w.now == -1 && w.lo == 8 && w.hi == 14 && w.rain == 83 && w.wind == 14 && w.sky == W_RAIN && !strcmp(w.desc, "Pioggia leggera"), "adesso");
    check(w.hh[0] == 23 && w.hh[1] == 0 && w.ht[0] == 9 && w.ht[2] == 0 && w.ht[3] == -2 && w.hi_[1] == I_CLOUD && w.hi_[2] == I_CLOUD && w.hi_[3] == I_MOON && w.hi_[4] == I_SNOW && w.hi_[5] == I_STORM, "ore, con un valore mancante e le icone di notte");
    check(w.day[0].wd == 3 && w.day[0].hi == 14 && w.day[1].ic == I_SUN && w.day[2].lo == -2 && w.day[2].ic == I_SNOW, "giorni");
    Weather v; bool any = false; std::string s = WX; for (size_t i = 0; i < s.size(); i += 7) { std::string k = s.substr(0, i); any |= parseWeather(k.c_str(), 2, v) && i < s.size() - 40; } check(!any || v.ok, "risposte tagliate a meta': nessun blocco"); check(!parseWeather("{\"error\":true,\"reason\":\"x\"}", 2, v) && !parseWeather("", 2, v), "errore del servizio riconosciuto"); }
  { // OpenWeather: 40 previsioni ogni 3 ore, spezzate a caso come arrivano dalla rete
    const uint32_t now = 1798020000;       // 23/12/2026, ora di Roma = UTC+1
    char nowJ[600]; snprintf(nowJ, sizeof(nowJ), "{\"coord\":{\"lon\":12.48,\"lat\":41.89},\"weather\":[{\"id\":803,\"main\":\"Clouds\",\"description\":\"broken {clouds\",\"icon\":\"04d\"}],\"base\":\"stations\",\"main\":{\"temp\":12.6,\"feels_like\":11,\"temp_min\":11,\"temp_max\":14},\"wind\":{\"speed\":5,\"deg\":200},\"dt\":%u,\"sys\":{\"sunrise\":1},\"timezone\":3600,\"id\":3169070,\"name\":\"Rome\",\"cod\":200}", now);
    std::string F = "{\"cod\":\"200\",\"message\":0,\"cnt\":40,\"list\":[";
    uint32_t t0 = now / 10800 * 10800 + 10800; float mx[5], mn[5]; for (int i = 0; i < 5; i++) { mx[i] = -99; mn[i] = 99; }
    for (int i = 0; i < 40; i++) { uint32_t dt = t0 + i * 10800; int h = (dt + 3600) / 3600 % 24; float t = 8 + 6 * sinf((h - 7) / 24.f * 6.2832f) - i * .1f; int g = (dt + 3600) / 86400 - (now + 3600) / 86400; if (g < 5) { if (t > mx[g]) mx[g] = t; if (t < mn[g]) mn[g] = t; }
      char b[500]; snprintf(b, sizeof(b), "%s{\"dt\":%u,\"main\":{\"temp\":%.2f,\"feels_like\":1,\"temp_min\":%.2f,\"temp_max\":%.2f,\"pressure\":1015},\"weather\":[{\"id\":%d,\"main\":\"X\",\"description\":\"a \\\"}\\\" b\",\"icon\":\"10d\"}],\"clouds\":{\"all\":40},\"wind\":{\"speed\":3},\"visibility\":10000,\"pop\":%.2f,\"sys\":{\"pod\":\"%s\"},\"dt_txt\":\"2026-12-23 12:00:00\"}", i ? "," : "", dt, t, t, t, i == 1 ? 500 : i % 9 == 0 ? 800 : 802, i == 1 ? .85f : .1f, h < 7 || h > 17 ? "n" : "d"); F += b; }
    F += "],\"city\":{\"id\":1,\"name\":\"Rome\",\"coord\":{\"lat\":41.9,\"lon\":12.5},\"timezone\":3600}}";
    Weather w; int32_t off; uint32_t n0; bool a = parseOwNow(nowJ, w, off, n0); check(a && w.now == 13 && w.wind == 18 && !strcmp(w.desc, "Nuvoloso") && w.veiled && off == 3600 && n0 == now && w.src == 1, "OpenWeather, adesso");
    OwForecast f; uint32_t r = 5; for (size_t i = 0; i < F.size();) { r = r * 1664525 + 1013904223; int k = 1 + (r >> 20) % 300; if (i + k > F.size()) k = F.size() - i; f.feed(F.data() + i, k); i += k; }
    bool ok = f.finish(w, off, now); int h1 = (t0 + 3600) / 3600 % 24;
    printf("    risposta di %u byte; ore %d %d %d, domani %d/%d\n", (unsigned)F.size(), w.hh[0], w.hh[1], w.hh[2], w.day[0].lo, w.day[0].hi);
    check(ok && w.hh[0] == h1 && w.hh[1] == (h1 + 3) % 24 && w.hi_[1] == I_RAIN, "OpenWeather, prossime ore a passi di 3");
    check(w.day[0].hi == lrintf(mx[1]) && w.day[0].lo == lrintf(mn[1]) && w.day[2].hi == lrintf(mx[3]) && w.day[0].wd == ((now + 3600) / 86400 + 5) % 7, "OpenWeather, giorni"); check(w.rain == 85 || w.rain == 10, "OpenWeather, probabilita' di pioggia");
    OwForecast g; g.feed(F.data(), 3000); Weather v = w; check(!g.finish(v, off, now), "OpenWeather, risposta tagliata: non si usa"); check(!parseOwNow("{\"cod\":401,\"message\":\"Invalid API key\"}", v, off, n0), "OpenWeather, chiave rifiutata"); }
  { int32_t n = 0; char u[40]; check(!parseFollowers("{\"username\":\"wired.velvet\",\"followers_count\":1249,\"id\":\"178\"}", 200, n, u, 40) && n == 1249 && !strcmp(u, "wired.velvet"), "follower, risposta semplice");
    check(!parseFollowers("{\"data\":[{\"username\":\"x\",\"followers_count\": 12}]}", 200, n, u, 40) && n == 12, "follower, risposta dentro data"); check(parseFollowers("{\"error\":{\"message\":\"Error validating \\\"access\\\" token\",\"type\":\"OAuthException\",\"code\":190}}", 400, n, u, 40) == 1, "accesso scaduto"); check(parseFollowers("<html>", 503, n, u, 40) == 2, "servizio fermo");
    float la, lo; check(parsePlace("{\"results\":[{\"id\":1,\"name\":\"Campobasso\",\"latitude\":41.56,\"longitude\":14.66}]}", la, lo) && fabsf(la - 41.56f) < .01f && !parsePlace("{\"generationtime_ms\":0.2}", la, lo), "ricerca della citta'"); check(civilDay(1970, 1, 1) == 0 && civilDay(2026, 12, 22) == 20809, "giorni del calendario"); }

  printf("-- disegno durante tutto questo\n");
  { Sim q(2, 22, 58, 0xFFFFFFFFu - 60000); Weather w; parseWeather(WX, 2, w); q.a.setWeather(w); q.a.setCount(0, 1248); static uint16_t strip[320 * 16]; uint32_t r = 7; bool bad = false;
    for (int i = 0; i < 60000; i++) { r = r * 1664525 + 1013904223; int k = r >> 24; if (k < 3) q.press(1 + k % 2); else if (k == 4) q.tap(); else if (k == 5) q.a.setCount(k & 1, 1200 + (r >> 8 & 255)); else if (k == 6) { q.a.touchDown(r >> 8 & 255, 100); } else if (k == 7) q.a.touchUp(); else if (k == 8) { q.a.setup.on = q.a.wantSetup; } else if (k == 9 && q.a.wantSetup) { q.a.setup.on = false; q.a.setupSaved(); }
      q.frame(); if (i % 4 == 0) { q.a.draw(*q.c); if (i % 40 == 0) for (int y = 0; y < 240; y += 16) q.c->lines(y, 16, strip); } bad |= q.c->overflow || !(q.a.bright >= 0 && q.a.bright <= 1.001f) || q.a.ex < 0 || q.a.ex >= NEXPR; }
    check(!bad, "60.000 fotogrammi con pressioni e tocchi a caso, attraverso il giro dei millisecondi"); printf("    massimi: vertici %d, contorni %d, forme %d, testo %d, lati %d\n", q.c->usedV, q.c->usedC, q.c->usedCmd, q.c->usedT, q.c->usedE); }
  printf(fails ? "\n%d prove fallite\n" : "\ntutto ok\n", fails);
  return fails ? 1 : 0;
}
