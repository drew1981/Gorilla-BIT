#include "pages.h"
#include <stdio.h>
#include <stdlib.h>
#include "../config.h"
#include "../core/qrcodegen.h"

static const float PI_ = 3.14159265f;
static inline float fmodp(float v, float m) { return v - floorf(v / m) * m; }

// "-3" con il segno tipografico
static const char* deg(int v, char* b, const char* tail = "°") { sprintf(b, "%s%d%s", v < 0 ? "−" : "", abs(v), tail); return b; }

void fmtDots(int32_t n, char* out) {
  char b[16];
  sprintf(b, "%ld", (long)n);
  int L = (int)strlen(b), k = 0;
  for (int i = 0; i < L; i++) { if (i && (L - i) % 3 == 0) out[k++] = '.'; out[k++] = b[i]; }
  out[k] = 0;
}
int32_t milestone(int32_t n, int32_t& from) {
  int32_t s = n < 1000 ? 100 : n < 5000 ? 250 : n < 20000 ? 1000 : 5000;
  from = n / s * s;
  return from + s;
}
static float fitSize(const char* s, float size, float w) { float k = Canvas::textWidth(s, size); return k > w ? size * w / k : size; }

void drawClock(Canvas& c, const LocalTime& lt, bool colon, Col col) {
  char h[4] = "--", m[4] = "--";
  if (lt.ok) { sprintf(h, "%02d", lt.h % 24); sprintf(m, "%02d", lt.m % 60); }
  c.text(h, 271, 27, 18, col, A_RIGHT);
  if (colon || !lt.ok) c.text(":", 274, 26, 18, col, A_CENTER);
  c.text(m, 277, 27, 18, col);
}
static void pips(Canvas& c, int n, int i, Col col) {
  for (int k = 0; k < n; k++) { c.alpha(k == i ? 1 : .35f); c.ellipse(160 + (k - (n - 1) / 2.f) * 11, 232, 3, 3); c.fill(col); }
  c.alpha(1);
}

// ---------------- meteo ----------------
static void cloud(Canvas& c, float x, float y, float s, Col col) {
  c.ellipse(x - 24 * s, y + 4 * s, 19 * s, 18 * s); c.fill(col);
  c.ellipse(x, y - 9 * s, 25 * s, 25 * s); c.fill(col);
  c.ellipse(x + 25 * s, y + 2 * s, 20 * s, 19 * s); c.fill(col);
  c.rrect(x - 43 * s, y + 2 * s, 88 * s, 21 * s, 10 * s); c.fill(col);
}
static void sun(Canvas& c, float x, float y, float r, float t, Col ray = rgb(0xfff6c9), Col disc = rgb(0xff7a1a)) {
  for (int i = 0; i < 10; i++) {
    float q = t * .4f + i * PI_ / 5, k = 1.3f + .07f * sinf(t * 3 + i * 2);
    c.path(); c.moveTo(x + cosf(q) * r * k, y + sinf(q) * r * k); c.lineTo(x + cosf(q) * r * (k + .32f), y + sinf(q) * r * (k + .32f));
    c.stroke(ray, r * .2f);
  }
  c.ellipse(x, y, r, r); c.fill(disc);
}
static void moon(Canvas& c, float x, float y, float r, Col bg) {
  c.ellipse(x, y, r, r); c.fill(rgb(0xffe9a3));
  c.ellipse(x + r * .48f, y - r * .28f, r * .86f, r * .86f); c.fill(bg);
}
static void bolt(Canvas& c, float x, float y, float s, Col col) {
  c.path();
  c.moveTo(x + 4 * s, y - 18 * s); c.lineTo(x - 11 * s, y + 4 * s); c.lineTo(x - 1 * s, y + 4 * s); c.lineTo(x - 6 * s, y + 22 * s);
  c.lineTo(x + 12 * s, y - 4 * s); c.lineTo(x + 2 * s, y - 4 * s); c.close();
  c.fill(col);
}
static void flake(Canvas& c, float x, float y, float r, Col col) {
  for (int i = 0; i < 3; i++) {
    float a = i * PI_ / 3;
    c.path(); c.moveTo(x - cosf(a) * r, y - sinf(a) * r); c.lineTo(x + cosf(a) * r, y + sinf(a) * r); c.stroke(col, 2.4f);
  }
}
static void icon(Canvas& c, Icon k, float x, float y, float s, float t, Col bg) {
  switch (k) {
    case I_SUN: sun(c, x, y, 12 * s, t); return;
    case I_MOON: moon(c, x, y, 13 * s, bg); return;
    case I_PARTLY: sun(c, x + 9 * s, y - 7 * s, 8 * s, t); cloud(c, x - 2 * s, y + 5 * s, .36f * s, WHITE); return;
    default: break;
  }
  cloud(c, x, y - 3 * s, .4f * s, k == I_STORM ? rgb(0xc9bdf0) : WHITE);
  if (k == I_RAIN)
    for (int i = -1; i <= 1; i++) { c.path(); c.moveTo(x + i * 8 * s + 2, y + 11 * s); c.lineTo(x + i * 8 * s - 1, y + 17 * s); c.stroke(rgb(0x8fd0ff), 2.6f * s); }
  if (k == I_STORM) bolt(c, x, y + 11 * s, .5f * s, rgb(0xffe14a));
  if (k == I_SNOW) for (int i = -1; i <= 1; i += 2) flake(c, x + i * 8 * s, y + 14 * s, 3.6f * s, rgb(0x2f7fc4));
  if (k == I_FOG)
    for (int i = 0; i < 2; i++) { c.path(); c.moveTo(x - 13 * s, y + (11 + i * 6) * s); c.lineTo(x + 13 * s, y + (11 + i * 6) * s); c.stroke(rgb(0xefeaff), 3 * s); }
}

struct SkyLook { Col bg, ink; int mini; MiniAcc acc; };
static const SkyLook SKY[7] = {
  {rgb(0xffbe1f), rgb(0x3a2200), X_FELICE, M_SUN},        {rgb(0x3f8cf0), WHITE, X_NORMALE, M_NONE},
  {rgb(0x2c56b8), WHITE, X_NORMALE, M_UMBRELLA},          {rgb(0x43287f), WHITE, X_SORPRESO, M_UMBRELLA},
  {rgb(0xbfe8ff), rgb(0x123256), X_FELICE, M_SCARF},      {rgb(0xa59bc4), rgb(0x221a3a), X_SOSPETTOSO, M_NONE},
  {rgb(0x161b52), WHITE, X_DORME, M_NONE}};
static const char* DAYS[7] = {"Domenica", "Lunedì", "Martedì", "Mercoledì", "Giovedì", "Venerdì", "Sabato"};

// pagina senza dati: dice perche' e cosa fare
static void emptyPage(Canvas& c, float t, const char* a, const char* b, int mood) {
  c.begin(SKY[W_NIGHT].bg);
  c.text(a, 18, 96, fitSize(a, 24, 284), WHITE);
  c.alpha(.85f); c.text(b, 18, 124, fitSize(b, 17, 284), WHITE); c.alpha(1);
  drawMini(c, 160, 212, .3f, mood, t, M_NONE);
}
static const char* netWhy(const Status& st, const char*& hint) {
  switch (st.net) {
    case N_NOWIFI: hint = "Tieni il dito fermo sullo schermo"; return "Manca il Wi-Fi";
    case N_CONNECTING: hint = "Ancora un momento"; return "Mi collego al Wi-Fi";
    case N_LOST: hint = "Riprovo da solo ogni mezzo minuto"; return "Wi-Fi non raggiungibile";
    default: hint = "Ancora un momento"; return "Chiedo i dati";
  }
}

void drawWeather(Canvas& c, float t, int sub, const Weather& w, const Status& st, const LocalTime& lt, bool colon) {
  if (!w.ok) {
    const char* hint; const char* why = netWhy(st, hint);
    emptyPage(c, t, why, hint, st.net == N_NOWIFI || st.net == N_LOST ? X_SOSPETTOSO : X_CONCENTRATO);
    c.text("Meteo", 18, 28, 18, WHITE);
    drawClock(c, lt, colon, WHITE);
    return;
  }
  const SkyLook& k = SKY[w.sky];
  char b[48], b2[12], b3[12];
  c.begin(k.bg);
  if (w.sky == W_NIGHT)
    for (int i = 0; i < 26; i++) { c.alpha(.35f + .5f * fabsf(sinf(t * 1.3f + i))); c.rrect(i * 83 % 318, i * 47 % 170, 2, 2, 0); c.fill(WHITE); }
  c.alpha(1);
  if (w.sky == W_RAIN || w.sky == W_STORM)
    for (int i = 0; i < 34; i++) {
      float y = fmodp(i * 61 % 260 + t * (230 + i % 5 * 22), 268) - 14, x = i * 47 % 340 - y * .12f;
      c.path(); c.moveTo(x, y); c.lineTo(x - 2.4f, y + 13); c.stroke(w.sky == W_RAIN ? rgb(0x4677dc) : rgb(0x6148a8), 2.5f);
    }
  if (w.sky == W_SNOW)
    for (int i = 0; i < 30; i++) {
      float y = fmodp(i * 61 % 260 + t * (20 + i % 5 * 7), 256) - 8, x = i * 47 % 330 + sinf(t + i) * 10;
      c.ellipse(x, y, 2 + i % 3, 2 + i % 3); c.fill(WHITE);
    }
  if (w.sky == W_FOG)
    for (int i = 0; i < 5; i++) { c.alpha(.19f); c.rrect(-60 + sinf(t * .35f + i * 1.7f) * 46 + i * 24, 58 + i * 36, 300, 17, 9); c.fill(WHITE); }
  c.alpha(1);
  if (sub == 0) {
    if (w.sky == W_STORM && fmodp(t, 4.3f) < .12f) { c.rrect(0, 0, 320, 240, 0); c.fill(rgb(0xd9ccff)); }
    switch (w.sky) {
      case W_SUN: sun(c, 226, 98, 34, t); break;
      case W_CLOUDS:
        if (!w.veiled) sun(c, 252, 74, 24, t, rgb(0xffe9a0), rgb(0xffb81f));
        cloud(c, 222 + sinf(t * .5f) * 6, w.veiled ? 96 : 106, 1, WHITE);
        cloud(c, 284 - sinf(t * .4f) * 8, 62, .45f, rgb(0xcfe2ff));
        break;
      case W_RAIN: cloud(c, 238 + sinf(t * .5f) * 5, 84, 1.05f, rgb(0xdfeaff)); break;
      case W_STORM: cloud(c, 236, 82, 1.1f, rgb(0xb7a6ea)); if (fmodp(t, 1.9f) < 1.1f) bolt(c, 236, 122, 1.35f, rgb(0xffe14a)); break;
      case W_SNOW: cloud(c, 236 + sinf(t * .5f) * 5, 82, 1.05f, WHITE); break;
      case W_FOG: cloud(c, 236, 84, 1, rgb(0xefeaff)); break;
      case W_NIGHT: moon(c, 238, 86, 34, k.bg); break;
    }
    c.text(st.city, 18, 28, fitSize(st.city, 18, 200), k.ink);
    c.text(deg(w.now, b2), 14, 124, 92, k.ink);
    c.text(w.desc, 18, 156, fitSize(w.desc, 22, 200), k.ink);
    c.alpha(.85f);
    sprintf(b, "min %s   max %s", deg(w.lo, b2), deg(w.hi, b3)); c.text(b, 18, 184, 17, k.ink);
    sprintf(b, "pioggia %d%%   vento %d km/h", w.rain, w.wind); c.text(b, 18, 208, fitSize(b, 15, 204), k.ink);
    c.alpha(1);
    drawMini(c, 268, w.sky == W_SNOW ? 203 : 212, .27f, k.mini, t, k.acc);
  } else if (sub == 1) {
    c.text("Prossime ore", 18, 28, 18, k.ink);
    int lo = 127, hi = -127;
    for (int v : w.ht) { if (v < lo) lo = v; if (v > hi) hi = v; }
    lo -= 3;
    for (int i = 0; i < 6; i++) {
      float x = 34 + i * 50.5f, bh = 22 + (float)(w.ht[i] - lo) / (hi - lo) * 50;
      c.alpha(.22f); c.rrect(x - 19, 196 - bh, 38, bh, 9); c.fill(k.ink); c.alpha(1);
      icon(c, w.hi_[i], x, 70, 1.05f, t + i, k.bg);
      c.text(deg(w.ht[i], b2), x, 188 - bh, 21, k.ink, A_CENTER);
      sprintf(b, "%02d", w.hh[i] % 24); c.text(b, x, 217, 15, k.ink, A_CENTER);
    }
  } else {
    c.text("Prossimi giorni", 18, 28, 18, k.ink);
    for (int i = 0; i < 3; i++) {
      float y = 80 + i * 54;
      c.alpha(.16f); c.rrect(12, y - 24, 296, 46, 13); c.fill(k.ink); c.alpha(1);
      c.text(i ? DAYS[w.day[i].wd % 7] : "Domani", 26, y + 7, 20, k.ink);
      icon(c, w.day[i].ic, 188, y - 2, 1, t + i, k.bg);
      c.alpha(.8f); c.text(deg(w.day[i].lo, b2), 250, y + 7, 19, k.ink, A_RIGHT); c.alpha(1);
      c.text(deg(w.day[i].hi, b2), 298, y + 7, 23, k.ink, A_RIGHT);
    }
  }
  pips(c, 3, sub, k.ink);
  c.alpha(.7f); c.text(w.src ? "OpenWeather" : "Open-Meteo", 18, 236, 11, k.ink); c.alpha(1);   // fonte, richiesta dalle licenze
  drawClock(c, lt, colon, k.ink);
}

// ---------------- follower ----------------
struct Brand { const char* nm; Col bg, ink, acc, on; };
static const Brand BR[2] = {{PROFILE_0, rgb(0x35106b), WHITE, rgb(0xff5fb8), rgb(0x2a0a52)},
                            {PROFILE_1, rgb(0xffb400), rgb(0x201400), rgb(0x201400), rgb(0xffc93d)}};

static void rollNumber(Canvas& c, const Brand& br, int32_t n, const Roll& r, float x, float y, float z) {
  char a[16], b[16];
  fmtDots(n, a); fmtDots(n - r.d, b);
  float u = r.t / .6f;
  if (u >= 1 || strlen(a) != strlen(b)) { c.text(a, x, y, z, br.ink); return; }
  float e = 1 - powf(1 - u, 3), X = x, W = Canvas::textWidth(a, z);
  int dir = r.d < 0 ? -1 : 1;
  c.save();
  c.rrect(x - 4, y - z * .82f, W + 8, z * .98f, 0); c.clip();
  for (int i = 0; a[i]; i++) {
    char s[2] = {a[i], 0}, o[2] = {b[i], 0};
    if (a[i] == b[i]) c.text(s, X, y, z, br.ink);
    else { c.text(o, X, y - e * z * dir, z, br.ink); c.text(s, X, y + (1 - e) * z * dir, z, br.ink); }
    X += Canvas::textWidth(s, z);
  }
  c.restore();
}
static void bars(Canvas& c, const Brand& br, const Followers& f, float x, float y, float w, float h, int wd) {
  int m = 1;
  for (int v : f.week) if (v > m) m = v;
  float g = w / 7;
  for (int i = 0; i < 7; i++) {
    float bh = f.week[i] > 0 ? (float)f.week[i] / m * h : 0;
    if (bh < 4) bh = 4;
    c.alpha(i == 6 ? 1 : .5f);
    c.rrect(x + i * g + g * .14f, y - bh, g * .72f, bh, g * .3f < 5 ? g * .3f : 5); c.fill(br.acc);
    c.alpha(1);
    if (wd >= 0) { char s[2] = {DAYS[(wd + i + 1) % 7][0], 0}; c.text(s, x + i * g + g / 2, y + 17, 14, br.ink, A_CENTER); }
  }
}
static float pill(Canvas& c, const Brand& br, const char* s, float x, float y) {
  float w = Canvas::textWidth(s, 16) + 20;
  c.rrect(x, y - 17, w, 24, 12); c.fill(br.acc);
  c.text(s, x + 10, y + 1, 16, br.on);
  return w;
}
static const char* signedNum(int n, char* b, const char* tail) { sprintf(b, "%s%d%s", n > 0 ? "+" : n < 0 ? "−" : "", abs(n), tail); return b; }
static const char* linkWhy(const Status& st, int i) {
  if (st.net != N_ONLINE) return st.net == N_CONNECTING ? "mi collego" : "manca il Wi-Fi";
  switch (st.link[i]) {
    case L_NONE: return "da collegare";
    case L_EXPIRED: return "accesso scaduto";
    case L_ERROR: return "non risponde";
    default: return "un momento";
  }
}

void drawFollowers(Canvas& c, float t, int sub, const Followers f[2], const Roll r[2], const Status& st, int party, const LocalTime& lt, bool colon) {
  char b[40], n[16];
  if (sub == 0) {
    c.begin(BR[0].bg);
    c.rrect(160, 0, 160, 240, 0); c.fill(BR[1].bg);
    for (int i = 0; i < 2; i++) {
      const Brand& br = BR[i];
      float L = i * 160 + 16;
      c.text(br.nm, L, 58, 19, br.ink);
      if (f[i].ok) {
        fmtDots(f[i].n, n);
        rollNumber(c, br, f[i].n, r[i], L, 112, fitSize(n, 50, 126));
        pill(c, br, signedNum(f[i].week[6], b, " oggi"), L, 142);
        bars(c, br, f[i], i ? L + 32 : L, 212, 98, 48, -1);
      } else {
        c.text("–", L, 112, 50, br.ink);
        pill(c, br, linkWhy(st, i), L, 142);
      }
    }
    drawMini(c, 160, 202 - (party ? 12 : 0), .24f, party > 0 ? X_FESTA : party < 0 ? X_TRISTE : X_NORMALE, t, M_NONE);
    drawClock(c, lt, colon, BR[1].ink);
  } else {
    const int i = sub - 1;
    const Brand& br = BR[i];
    c.begin(br.bg);
    c.text(br.nm, 18, 30, 22, br.ink);
    if (f[i].ok) {
      fmtDots(f[i].n, n);
      rollNumber(c, br, f[i].n, r[i], 16, 110, fitSize(n, 84, 186));
      float w = pill(c, br, signedNum(f[i].week[6], b, " oggi"), 18, 143);
      c.text(signedNum(f[i].sum(), b, " in 7 giorni"), 28 + w, 144, 16, br.ink);
      bars(c, br, f[i], 212, 106, 92, 58, lt.ok ? lt.wd : -1);
      int32_t from, to = milestone(f[i].n, from);
      fmtDots(to, n); sprintf(b, "Traguardo %s", n); c.text(b, 18, 184, 17, br.ink);
      sprintf(b, "mancano %ld", (long)(to - f[i].n)); c.text(b, 302, 184, 17, br.ink, A_RIGHT);
      c.alpha(.25f); c.rrect(18, 194, 284, 16, 8); c.fill(br.acc); c.alpha(1);
      float bw = 284.f * (f[i].n - from) / (to - from);
      c.rrect(18, 194, bw < 16 ? 16 : bw, 16, 8); c.fill(br.acc);
    } else {
      c.text("–", 16, 110, 84, br.ink);
      pill(c, br, linkWhy(st, i), 18, 143);
      c.text("Tieni il dito fermo sullo schermo", 18, 184, 16, br.ink);
      c.text("per collegare il profilo", 18, 206, 16, br.ink);
    }
    drawClock(c, lt, colon, br.ink);
  }
  pips(c, 3, sub, sub == 2 ? BR[1].ink : WHITE);
}

// ---------------- configurazione ----------------
static uint8_t s_qr[qrcodegen_BUFFER_LEN_FOR_VERSION(6)];
static char s_qrText[96] = "";
static bool qrBit(int x, int y) { return qrcodegen_getModule(s_qr, x, y); }

void drawSetup(Canvas& c, float t, const Setup& s, bool wantSetup) {
  c.begin(BLACK);
  if (!s.on) {
    c.text(wantSetup ? "Preparo le impostazioni" : "Salvato", 160, 60, 22, WHITE, A_CENTER);
    drawMini(c, 160, 160, .42f, wantSetup ? X_CONCENTRATO : X_FELICE, t, M_NONE);
    return;
  }
  char want[96];
  if (s.ap) snprintf(want, sizeof(want), "WIFI:T:WPA;S:%s;P:%s;;", s.ssid, s.pass);
  else snprintf(want, sizeof(want), "%s/?k=%s", s.url, s.code);
  if (strcmp(want, s_qrText)) {
    static uint8_t tmp[qrcodegen_BUFFER_LEN_FOR_VERSION(6)];
    if (qrcodegen_encodeText(want, tmp, s_qr, qrcodegen_Ecc_LOW, 1, 6, qrcodegen_Mask_AUTO, true)) strcpy(s_qrText, want);
  }
  if (s_qrText[0]) {
    int n = qrcodegen_getSize(s_qr), p = 136 / (n + 4), w = (n + 4) * p;
    c.rrect(14, 14 + (150 - w) / 2, w, w, 6); c.fill(WHITE);
    c.dots(14 + 2 * p, 14 + (150 - w) / 2 + 2 * p, n, p, Col{0, 0, 0}, qrBit);
  }
  const Col hot = rgb(0xffcc2e), dim = rgb(0xb9aed6);
  float x = 166;
  if (s.ap) {
    c.text("Collega il telefono", x, 34, fitSize("Collega il telefono", 18, 146), WHITE);
    c.text("Inquadra il codice o", x, 58, 14, dim); c.text("scegli la rete Wi-Fi", x, 76, 14, dim);
    c.text(s.ssid, x, 102, fitSize(s.ssid, 21, 146), hot);
    c.text("password", x, 126, 14, dim);
    c.text(s.pass, x, 150, 21, hot);
    c.text("La pagina si apre da sola. Altrimenti:", 14, 190, 15, dim);
    c.text("192.168.4.1", 14, 214, 19, WHITE);
  } else {
    c.text("Impostazioni", x, 34, 21, WHITE);
    c.text("Inquadra il codice con", x, 58, 13.5f, dim); c.text("un telefono sulla", x, 76, 13.5f, dim); c.text("stessa rete Wi-Fi", x, 94, 13.5f, dim);
    c.text("codice", x, 122, 14, dim);
    c.text(s.code, x, 146, 22, hot);
    c.text("Oppure apri nel browser", 14, 190, 15, dim);
    c.text(s.url, 14, 214, fitSize(s.url, 19, 292), WHITE);
  }
  c.text("BOOT: capovolge lo schermo · due volte: esce", 160, 235, 12.5f, dim, A_CENTER);
}

// ---------------- accensione e spegnimento ----------------
void drawSplash(Canvas& c, float t, bool other) {
  c.begin(BLACK);
  float k = t < .5f ? t / .5f : 1, bl = t > 1.3f && t < 1.45f ? .08f : 1;
  Col a = EXPR[X_NORMALE].lit;
  for (int s = -1; s <= 1; s += 2) {
    float h = 44 * k * bl;
    c.rrect(160 + s * 30 - 16, 74 - h / 2, 32, h, 11); c.fill(a);
  }
  c.alpha(k);
  c.text("Gorilla", 160, 140, 30, rgb(0xffb400), A_CENTER);
  c.text("BIT", 160, 196, 62, WHITE, A_CENTER);
  if (other) c.text("premi BOOT: altro firmware", 160, 226, 15, rgb(0xffcc2e), A_CENTER);
  c.alpha(1);
}
void drawOff(Canvas& c, bool battery) {
  c.begin(BLACK);
  for (int s = -1; s <= 1; s += 2) { c.path(); c.arc(160 + s * 40, 84, 18, 18, PI_ * .16f, PI_ * .84f); c.stroke(EXPR[X_DORME].lit, 8); }
  c.text(battery ? "Batteria scarica" : "A presto", 160, 160, 30, WHITE, A_CENTER);
  c.text(battery ? "ricarica, poi premi RESET" : "premi RESET per riaccendermi", 160, 188, 16, rgb(0x9a90bd), A_CENTER);
}
