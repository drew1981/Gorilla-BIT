#include "app.h"
#include <stdio.h>
#include <stdlib.h>

static inline float cl01(float v, float a = 0, float b = 1) { return v < a ? a : v > b ? b : v; }

float App::rnd(float a, float b) {
  rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
  return a + (b - a) * (rng & 0xFFFFFF) / 16777216.f;
}
void App::later(float secs, Job j) {
  for (auto& q : jobs) if (!q.j) { q.t = now + (uint32_t)(secs * 1000); q.j = j; return; }
}
void App::say(const char* s, float secs) { snprintf(msg, sizeof(msg), "%s", s); msgT = now + (uint32_t)(secs * 1000); }
void App::show(int id, float secs) {
  next = id; blink = true; man = true;
  manT = now + (uint32_t)(secs * 1000);
  actT = manT + (uint32_t)rnd(4000, 8000);
}
void App::go(int q) { if (q != page || trd > 0) { to = q; trd = 1; } }

void App::begin(uint32_t n, uint32_t seed, bool otherFirmware) {
  now = last = t0 = n;
  rng = seed ? seed : 1;
  other = otherFirmware;
  splashT = n + 2600;
  p = EXPR[X_NORMALE].p;
  for (int i = 0; i < Pose::N; i++) v[i] = 0;
  lastUser = aloneT = workT = n;
  blinkT = n + 5000; gazeT = n; actT = n + 12000;
  tr = 1; trd = 0; cl = 1;
}

// ---------------- persone ----------------
bool App::wake() {
  lastUser = aloneT = now;
  bool was = asleep != AWAKE;
  asleep = AWAKE;
  if (time.ok && time.h >= 5 && time.h < 12 && greetDay != time.day && !setup.on && !wantSetup) {
    greetDay = time.day;
    later(.5f, J_GREET);
    return true;
  }
  if (was) { next = X_NORMALE; blink = true; man = false; actT = now + 6000; }
  return was;
}
void App::greet(bool byUser) {
  if (page) return;
  show(X_NORMALE, 6);                // al buongiorno faccia normale
  char b[64];
  if (weather.ok && weather.rain > 50) snprintf(b, sizeof(b), "%d° e %s: ombrello!", weather.now, weather.sky == W_SNOW ? "neve" : "pioggia");
  else if (weather.ok) snprintf(b, sizeof(b), "Buongiorno! Oggi %d°", weather.hi);
  else snprintf(b, sizeof(b), "Buongiorno!");
  say(b, 5.5f);
  if (byUser) { if (nightD[0]) later(6.2f, J_NIGHT0); if (nightD[1]) later(nightD[0] ? 11.2f : 6.2f, J_NIGHT1); }
}
void App::react(int i, int d, bool overnight) {
  static const char* NM[2] = {PROFILE_0, PROFILE_1};
  party = d > 0 ? 1 : -1;
  partyT = now + 4500;
  light(d > 0 ? (i ? rgb(0xffb400) : rgb(0xff5fb8)) : rgb(0x5b93f2), 4.5f);
  roll[i].t = 0; roll[i].d = d;
  if (setup.on || wantSetup) return;
  if (page == 2 && !trd) return;     // sulla pagina dei follower festeggia quello piccolo
  if (page == 1) { back = 1; backT = now + 5200; go(0); }
  char b[64], n[16];
  fmtDots(fol[i].n, n);
  if (overnight) snprintf(b, sizeof(b), "Stanotte %s%d %s", d > 0 ? "+" : "−", abs(d), NM[i]);
  else if (d == 1) snprintf(b, sizeof(b), "%s: siamo %s!", NM[i], n);
  else if (d > 1) snprintf(b, sizeof(b), "%s +%d: siamo %s!", NM[i], d, n);
  else snprintf(b, sizeof(b), "%s: %s", NM[i], n);
  show(d > 0 ? X_FESTA : X_TRISTE, 4.7f);
  say(b, 4.7f);
}
void App::setCount(int i, int32_t count) {
  bool first = !fol[i].ok;
  uint32_t day = fol[i].day;
  int d = fol[i].update(count, time.ok ? time.day : 0);
  if (d || first || day != fol[i].day) saveFollowers = true;
  if (first || !d) return;
  if (asleep == NIGHT) { nightD[i] += d; return; }      // di notte non si sveglia: lo racconta al mattino
  if (asleep) { asleep = AWAKE; aloneT = now; }
  react(i, d, false);
}
void App::setBattery(float volts) {
  bool low = volts > 3.0f && volts < 3.5f;
  if (volts >= 3.6f) battWarned = false;
  if (!low || (battWarned && before(battT)) || setup.on || splash()) return;
  battWarned = true;
  battT = now + 600000;
  light(rgb(0xff3b30), 5);
  if (page) return;
  show(X_TRISTE, 5);
  say("Ho fame: attacca la USB", 4.8f);
}

// ---------------- tasto ----------------
void App::single() {
  if (page == 0) show((ex + 1) % NEXPR, 15);
  else sub[page] = (sub[page] + 1) % 3;
}
void App::bootState(bool pressed, bool busy, float h) {
  // durante il logo BOOT passa all'altro firmware
  if (splash() && pressed && !btn && other) switchWanted = true;
  btn = pressed;
  shut = busy && page == 0 && !trd && !setup.on && !wantSetup && !splash();
  hold = h;
}
void App::bootEvent(int ev) {
  if (ev == BB_OFF) { offT = now + 1300; page = 0; trd = 0; tr = 0; wantSetup = false; msgT = now; show(X_DORME, 9); return; }
  if (splash() || offT) return;
  if (setup.on || wantSetup) {
    if (ev == BB_SINGLE) flipWanted = true;
    else { wantSetup = false; page = 0; tr = 1; trd = -1; }
    lastUser = aloneT = now;
    return;
  }
  bool was = wake();
  if (ev == BB_DOUBLE) { back = -1; go((page + 1) % 3); }
  else if (!was) single();
}

// ---------------- tocco ----------------
void App::look(float x, float y) {
  tg = cl01((x / SCR_W - .5f) * 2.4f, -1, 1);
  tg2 = cl01((y / SCR_H - .45f) * 2.2f, -1, 1);
  gazeT = now + 1000;
}
void App::touchDown(float x, float y) {
  if (splash() || offT) return;
  touching = true; longDone = false;
  pet = 0; lx = x; ly = y; touchT = now;
  look(x, y);
}
void App::touchMove(float x, float y) {
  if (!touching) return;
  float d = sqrtf((x - lx) * (x - lx) + (y - ly) * (y - ly));
  if (d < 5) return;                 // il pannello resistivo trema
  pet += d; lx = x; ly = y;
  if (page || setup.on || wantSetup || longDone) return;
  look(x, y);
  if (pet > 220 && pet < 900 && ex != X_INNAMORATO && next < 0) { wake(); show(X_INNAMORATO, 4); }
  if (pet > 1100 && ex != X_TIMIDO && next < 0) show(X_TIMIDO, 4);
}
void App::touchUp() {
  if (!touching) return;
  touching = false;
  if (longDone || setup.on || wantSetup || pet > 60) { lastUser = aloneT = now; return; }
  bool was = wake();
  if (page) return;
  if (was) { if (night()) show(X_SORPRESO, 1.8f); return; }
  int k = 0;
  for (int i = 0; i < npoke; i++) if (now - pokes[i] < 4000) pokes[k++] = pokes[i];
  if (k > 7) { for (int i = 1; i < k; i++) pokes[i - 1] = pokes[i]; k--; }
  pokes[k++] = now;
  npoke = k;
  if (k >= 7) show(X_STORDITO, 4);
  else if (k >= 4) show(X_ARRABBIATO, 4);
  else show(X_SORPRESO, 1.8f);
}
void App::setupSaved() {
  wantSetup = false;
  page = 0; tr = 1; trd = -1;
  lastUser = aloneT = now;
  show(X_FELICE, 5);
  say("Salvato!", 4);
}

// ---------------- vita propria ----------------
void App::idle() {
  float a = rnd(0, 1);
  bool w = working();
  if (a < (w ? .26f : .34f)) { tg = rnd(0, 1) < .5f ? -1 : 1; tg2 = rnd(-.4f, .3f); gazeT = now + 1400; actT = now + (uint32_t)rnd(3000, 6000); }
  else if (a < (w ? .36f : .46f)) { blink = true; later(.3f, J_BLINK); actT = now + (uint32_t)rnd(3000, 6000); }
  else if (a < (w ? .46f : .62f)) show(X_FELICE, 3);
  else if (a < (w ? .53f : .72f)) show(X_OCCHIOLINO, 2.6f);
  else if (a < (w ? .60f : .82f)) show(X_SOSPETTOSO, 3.4f);
  else if (a < (w ? .70f : .91f)) show(X_MUSICA, 8);
  else show(X_CONCENTRATO, w ? 18 : 6);
}
void App::habits() {
  const bool n = night(), busy = setup.on || wantSetup || offT || splash();
  // giorno nuovo: la settimana dei follower scorre anche senza letture
  if (time.ok) for (auto& f : fol) if (f.ok && f.roll(time.day)) saveFollowers = true;
  if (busy) { aloneT = lastUser = workT = now; return; }
  // notte e mattina
  if (wasNight && !n && asleep == NIGHT) { asleep = AWAKE; aloneT = now; next = X_NORMALE; blink = true; man = false; greet(false); }
  wasNight = n;
  if (asleep == AWAKE && page == 0 && !man && !trd) {
    if (n && now - lastUser > NIGHT_WAKE_S * 1000u) { asleep = NIGHT; next = X_DORME; blink = true; }
    else if (!n && now - aloneT > ALONE_MIN * 60000u) { asleep = NAP; napT = now + NAP_MIN * 60000u; next = X_DORME; blink = true; }
  }
  if (asleep == NAP && n) asleep = NIGHT;
  if (asleep == NAP && !before(napT)) { asleep = AWAKE; aloneT = now; next = X_NORMALE; blink = true; actT = now + 4000; }
  // pausa caffe'
  if (!working()) workT = now;
  else if (now - workT > BREAK_MIN * 60000u) {
    workT = now;
    asleep = AWAKE; aloneT = now;
    if (page) { back = page; backT = now + 13000; go(0); }
    show(X_CAFFE, 12);
    char b[48];
    snprintf(b, sizeof(b), "Pausa? %d minuti di lavoro", BREAK_MIN);
    say(b, 5);
    light(rgb(0xff8a2b), 6);
  }
}
void App::run(Job j) {
  switch (j) {
    case J_BLINK: blink = true; break;
    case J_GREET: greet(true); break;
    case J_NIGHT0: if (nightD[0]) react(0, nightD[0], true); nightD[0] = 0; break;
    case J_NIGHT1: if (nightD[1]) react(1, nightD[1], true); nightD[1] = 0; break;
    case J_NORMAL: next = rest(); blink = true; break;
    case J_SETUP: if (status.net == N_NOWIFI) { wantSetup = true; setupT = now; } break;
    default: break;
  }
}

void App::step(uint32_t n) {
  now = n;
  dt = (n - last) * .001f;
  if (dt > .1f) dt = .1f;
  last = n;
  T = ((n - t0) % 3600000u) * .001f;
  if (!started) {
    if (splash()) return;
    started = true;
    trd = -1; tr = 1; cl = 1;
    show(X_FELICE, 4.5f);
    if (status.net == N_NOWIFI) { say("Ciao! Mi serve il Wi-Fi", 4); later(4.2f, J_SETUP); }
    else say("Ciao, sono " BIT_NAME "!", 3.5f);
  }
  for (auto& q : jobs) if (q.j && !before(q.t)) { Job j = q.j; q.j = J_NONE; run(j); }
  if (offT && !before(offT)) offWanted = 1;
  habits();
  if (touching && !longDone && pet < 40 && now - touchT > 2000) { longDone = true; if (!setup.on && !wantSetup) { wantSetup = true; setupT = now; } }
  if (wantSetup && now - setupT > 600000u) { wantSetup = false; page = 0; }

  // espressione e palpebre
  if (!before(blinkT)) { if (!asleep) blink = true; blinkT = now + (uint32_t)rnd(2000, 5500); }
  if (shut || blink) {
    cl += dt * 12;
    if (cl >= 1) {
      cl = 1; blink = false;
      if (next >= 0 && !shut) { ex = next; next = -1; exT = now; }
    }
  } else cl = cl01(cl - dt * 8);
  if (man && !before(manT) && !offT) { man = false; if (ex != rest()) { next = rest(); blink = true; } }
  if (!man && !asleep && page == 0 && ex == X_NORMALE && next < 0 && !before(actT) && !shut && !offT && !setup.on) idle();

  // molla verso la posa dell'espressione, a passi brevi per restare stabile
  const Expr& e = EXPR[ex];
  const float K = 170, D = ex == X_DORME ? 22 : 15;
  int steps = (int)(dt / .017f) + 1;
  float h = dt / steps;
  for (int s = 0; s < steps; s++)
    for (int i = 0; i < Pose::N; i++) { v[i] += ((e.p[i] - p[i]) * K - v[i] * D) * h; p[i] += v[i] * h; }
  float m = cl01(dt * 11), tc[3] = {(float)e.lit.r, (float)e.lit.g, (float)e.lit.b};
  for (int i = 0; i < 3; i++) litf[i] += (tc[i] - litf[i]) * m;
  lit = Col{(uint8_t)litf[0], (uint8_t)litf[1], (uint8_t)litf[2]};

  // sguardo
  if (!touching && !before(gazeT)) { tg = rnd(-.55f, .55f); tg2 = rnd(-.35f, .35f); gazeT = now + (uint32_t)rnd(700, 2600); }
  float gx = tg, gy = tg2;
  if (ex == X_CONCENTRATO) { float u = T * .45f; gx = (u - floorf(u) - .5f) * 1.3f; gy = .35f; }
  if (ex == X_SOSPETTOSO) { gx = sinf(T * 1.4f) * .95f; gy = 0; }
  if (ex == X_DORME) gx = gy = 0;
  gx = cl01(gx + e.p.gx, -1, 1); gy = cl01(gy + e.p.gy, -1, 1);
  float gk = cl01(dt * (touching ? 16 : 13));
  g += (gx - g) * gk; g2 += (gy - g2) * gk;
  lift += ((before(msgT) ? 24.f : 0.f) - lift) * cl01(dt * 6);

  // cambio pagina: lo schermo si chiude come una palpebra
  if (trd) {
    tr = cl01(tr + trd * dt * 5.5f);
    if (trd > 0 && tr >= 1) { page = to; trd = -1; }
    else if (trd < 0 && tr <= 0) trd = 0;
  }
  for (auto& r : roll) if (r.t < 9) r.t += dt;
  if (party && !before(partyT)) party = 0;
  if (back >= 0 && !before(backT)) { go(back); back = -1; }

  // luci
  bool dim = night() && now - lastUser > NIGHT_WAKE_S * 1000u && !setup.on;
  float want = dim ? NIGHT_BRIGHT : asleep == NAP ? .35f : 1;
  bright += (want - bright) * cl01(dt * 2);
  if (fabsf(want - bright) < .004f) bright = want;
  ledK += ((before(ledT) && !night() ? 1.f : 0.f) - ledK) * cl01(dt * 5);
  float pulse = ledK * (.7f + .3f * sinf(T * 5));
  led = Col{(uint8_t)(ledCol.r * pulse), (uint8_t)(ledCol.g * pulse), (uint8_t)(ledCol.b * pulse)};
}

void App::draw(Canvas& c) {
  bool colon = now % 1000 < 550;
  if (!started) { drawSplash(c, (now - t0) * .001f, other); return; }
  if (setup.on || wantSetup) { drawSetup(c, T, setup, wantSetup); }
  else if (page == 0) {
    c.begin(BLACK);
    FaceIn in;
    in.p = &p; in.id = ex; in.lit = lit; in.t = T; in.age = (now - exT) * .001f;
    in.g = g; in.g2 = g2; in.cl = cl; in.lift = lift;
    drawFace(c, in);
    if (before(msgT)) {
      float z = 20, w = Canvas::textWidth(msg, z);
      if (w > 276) { z = z * 276 / w; w = 276; }
      c.rrect(160 - w / 2 - 15, 198, w + 30, 34, 17); c.fill(WHITE);
      c.text(msg, 160, 215 + z * .32f, z, rgb(0x231942), A_CENTER);
    }
  } else if (page == 1) drawWeather(c, T, sub[1], weather, status, time, colon);
  else drawFollowers(c, T, sub[2], fol, roll, status, party, time, colon);

  if (tr > 0) {
    float k = tr * tr * (3 - 2 * tr), h = k * 136;
    const Col lid = rgb(0x0d0820);
    c.path(); c.moveTo(0, 0); c.lineTo(320, 0); c.lineTo(320, h * 1.12f); c.quad(160, h * .78f, 0, h * 1.12f); c.close(); c.fill(lid);
    c.path(); c.moveTo(0, 240); c.lineTo(320, 240); c.lineTo(320, 240 - h * 1.12f); c.quad(160, 240 - h * .78f, 0, 240 - h * 1.12f); c.close(); c.fill(lid);
  }
  if (hold > 0) {
    c.alpha(.9f); c.rrect(0, 90, 320, 62, 0); c.fill(rgb(0x0d0820)); c.alpha(1);
    c.text("tieni premuto per spegnere", 160, 115, 18, WHITE, A_CENTER);
    c.alpha(.27f); c.rrect(60, 128, 200, 9, 5); c.fill(WHITE); c.alpha(1);
    c.rrect(60, 128, hold * 200 < 9 ? 9 : hold * 200, 9, 5); c.fill(WHITE);
  }
}
