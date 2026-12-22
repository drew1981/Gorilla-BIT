// BIT sul PC: stesso codice del firmware. Salva le schermate in PPM e misura il lavoro di disegno.
// Compilazione: sh build.sh      Uso: ./bit_preview /tmp/bit
#include <stdio.h>
#include <string>
#include <vector>
#include <chrono>
#include "../../GorillaBIT/src/app/app.h"

static Canvas cv;
static std::string dir;
static void save(const char* name) {
  static uint16_t strip[320 * 16];
  std::vector<uint8_t> px;
  for (int y = 0; y < 240; y += 16) {
    cv.lines(y, 16, strip);
    for (int i = 0; i < 320 * 16; i++) {
      uint16_t c = (uint16_t)((strip[i] >> 8) | (strip[i] << 8));
      px.push_back((uint8_t)((c >> 11) * 255 / 31)); px.push_back((uint8_t)(((c >> 5) & 63) * 255 / 63)); px.push_back((uint8_t)((c & 31) * 255 / 31));
    }
  }
  FILE* f = fopen((dir + "/" + name + ".ppm").c_str(), "wb");
  fprintf(f, "P6 320 240 255\n"); fwrite(px.data(), 1, px.size(), f); fclose(f);
}
static Weather sample(Sky s) {
  Weather w; w.ok = true; w.sky = s;
  struct R { const char* d; int8_t n, lo, hi; uint8_t r, wi; int8_t h[6]; Icon i[6]; };
  static const R q[7] = {
    {"Sereno", 24, 15, 26, 0, 8, {24, 25, 26, 25, 22, 19}, {I_SUN, I_SUN, I_SUN, I_SUN, I_PARTLY, I_MOON}},
    {"Poco nuvoloso", 18, 12, 20, 15, 11, {18, 19, 20, 19, 17, 15}, {I_PARTLY, I_CLOUD, I_CLOUD, I_PARTLY, I_CLOUD, I_CLOUD}},
    {"Pioggia leggera", 14, 9, 16, 80, 14, {14, 14, 13, 13, 12, 11}, {I_RAIN, I_RAIN, I_RAIN, I_CLOUD, I_CLOUD, I_PARTLY}},
    {"Temporale", 17, 13, 21, 95, 32, {17, 16, 16, 15, 15, 14}, {I_STORM, I_STORM, I_RAIN, I_RAIN, I_CLOUD, I_CLOUD}},
    {"Neve", 0, -3, 2, 70, 9, {0, 0, -1, -1, -2, -3}, {I_SNOW, I_SNOW, I_SNOW, I_CLOUD, I_CLOUD, I_MOON}},
    {"Nebbia fitta", 7, 4, 11, 10, 3, {7, 7, 8, 10, 9, 8}, {I_FOG, I_FOG, I_FOG, I_CLOUD, I_PARTLY, I_CLOUD}},
    {"Sereno", 11, 8, 19, 0, 6, {11, 10, 10, 9, 9, 8}, {I_MOON, I_MOON, I_MOON, I_MOON, I_MOON, I_MOON}}};
  const R& r = q[s];
  snprintf(w.desc, sizeof(w.desc), "%s", r.d);
  w.now = r.n; w.lo = r.lo; w.hi = r.hi; w.rain = r.r; w.wind = r.wi;
  for (int i = 0; i < 6; i++) { w.hh[i] = 11 + i; w.ht[i] = r.h[i]; w.hi_[i] = r.i[i]; }
  for (int i = 0; i < 3; i++) w.day[i] = Weather::Day{(int8_t)(r.lo + i - 1), (int8_t)(r.hi + 1 - i), r.i[i + 2], (uint8_t)(3 + i)};
  return w;
}

int main(int argc, char** argv) {
  dir = argc > 1 ? argv[1] : ".";
  char nm[40];
  // espressioni: stesse condizioni del confronto con il simulatore
  for (int i = 0; i < NEXPR; i++)
    for (int k = 0; k < 3; k++) {
      const Expr& e = EXPR[i];
      FaceIn in; in.p = &e.p; in.id = i; in.lit = e.lit; in.t = .45f + k * 1.37f; in.age = .3f + k * .9f;
      in.g = k * .4f - .3f; in.g2 = .2f - k * .2f; in.cl = 0;
      cv.begin(BLACK); drawFace(cv, in);
      snprintf(nm, sizeof(nm), "f%02d_%d", i, k); save(nm);
    }
  LocalTime lt; lt.ok = true; lt.h = 10; lt.m = 38; lt.wd = 2; lt.day = 20809;
  Status st; st.net = N_ONLINE; st.link[0] = st.link[1] = L_OK;
  for (int s = 0; s < 7; s++) { drawWeather(cv, 2.6f, 0, sample((Sky)s), st, lt, true); snprintf(nm, sizeof(nm), "w%d", s); save(nm); }
  drawWeather(cv, 2.6f, 1, sample(W_RAIN), st, lt, true); save("w7");
  drawWeather(cv, 2.6f, 2, sample(W_RAIN), st, lt, true); save("w8");
  { Weather w = sample(W_CLOUDS); w.veiled = true; snprintf(w.desc, sizeof(w.desc), "Coperto"); drawWeather(cv, 1, 0, w, st, lt, true); save("w9"); }
  Followers f[2]; Roll r[2];
  f[0].ok = true; f[0].n = 1248; f[0].day = 20809; int16_t a[7] = {4, 7, 3, 9, 5, 8, 6}, b[7] = {1, 2, 4, 2, 5, 3, 3};
  f[1].ok = true; f[1].n = 386; f[1].day = 20809;
  for (int i = 0; i < 7; i++) { f[0].week[i] = a[i]; f[1].week[i] = b[i]; }
  for (int s = 0; s < 3; s++) { drawFollowers(cv, 2.6f, s, f, r, st, 0, lt, true); snprintf(nm, sizeof(nm), "p%d", s); save(nm); }
  r[0].t = .2f; r[0].d = 1; f[0].n = 1250; drawFollowers(cv, 2.6f, 0, f, r, st, 1, lt, true); save("p3");
  // casi senza dati
  { Status n; Followers e[2]; Weather w; LocalTime no;
    drawWeather(cv, 1, 0, w, n, no, true); save("n0");
    n.net = N_ONLINE; n.link[1] = L_EXPIRED; drawWeather(cv, 1, 0, w, n, lt, true); save("n1");
    drawFollowers(cv, 1, 0, e, r, n, 0, lt, true); save("n2"); drawFollowers(cv, 1, 2, e, r, n, 0, lt, true); save("n3"); }
  Setup su; su.on = su.ap = true; snprintf(su.ssid, 33, "GorillaBIT-4F2A"); snprintf(su.pass, 12, "58204417"); drawSetup(cv, 1, su, true); save("s0");
  su.ap = false; snprintf(su.url, 48, "http://192.168.1.57"); snprintf(su.code, 8, "4821"); drawSetup(cv, 1, su, true); save("s1");
  drawSplash(cv, 1, true); save("s2"); drawOff(cv, false); save("s3"); drawOff(cv, true); save("s4");

  // carico: quante forme e quanto tempo di calcolo (sul PC) per i casi peggiori
  static uint16_t strip[320 * 16];
  auto t0 = std::chrono::steady_clock::now();
  int n = 0;
  for (float t = 0; t < 12; t += .033f) {
    for (int i = 0; i < NEXPR; i++) {
      FaceIn in; in.p = &EXPR[i].p; in.id = i; in.lit = EXPR[i].lit; in.t = t; in.age = fmodf(t, 3); in.g = sinf(t); in.g2 = cosf(t); in.cl = fmodf(t, 1) < .2f ? fmodf(t, 1) * 5 : 0;
      cv.begin(BLACK); drawFace(cv, in);
      for (int y = 0; y < 240; y += 16) cv.lines(y, 16, strip);
      n++;
    }
    for (int s = 0; s < 21; s++) { drawWeather(cv, t, s % 3, sample((Sky)(s / 3)), st, lt, true); for (int y = 0; y < 240; y += 16) cv.lines(y, 16, strip); n++; }
    for (int s = 0; s < 3; s++) { drawFollowers(cv, t, s, f, r, st, s ? 0 : 1, lt, true); for (int y = 0; y < 240; y += 16) cv.lines(y, 16, strip); n++; }
  }
  cv.begin(BLACK);
  double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  printf("%d fotogrammi, %.3f ms l'uno sul PC\nmassimi: vertici %d/%d, contorni %d/%d, forme %d/%d, testo %d/%d, lati %d/%d, traboccato: %s\n", n, ms / n,
         cv.usedV, Canvas::MAXV, cv.usedC, Canvas::MAXC, cv.usedCmd, Canvas::MAXCMD, cv.usedT, Canvas::MAXT, cv.usedE, Canvas::MAXE, cv.overflow ? "SI" : "no");
  printf("memoria: tela %u byte\n", (unsigned)sizeof(Canvas));
  return cv.overflow ? 1 : 0;
}
