#include "face.h"

static const float PI_ = 3.14159265f;
static inline float fmax2(float a, float b) { return a > b ? a : b; }
static inline float fmin2(float a, float b) { return a < b ? a : b; }
static inline float frac(float v) { return v - floorf(v); }
static inline float modf2(float v, float m) { return v - floorf(v / m) * m; }

static void eye(Canvas& c, int s, const FaceIn& o, EyeKind kind, float cl) {
  const Pose& p = *o.p;
  bool L = s < 0;
  float w = L ? p.w : p.w2, h = L ? p.h : p.h2, lid = L ? p.t1 : p.t2, low = L ? p.b1 : p.b2;
  float grow = 1 + o.g * s * .1f;
  w *= grow; h *= grow;
  c.save();
  c.translate(s * 58, -14);
  if (kind != K_EYE) {
    c.scale(1 + cl * .12f, 1 - cl * .92f);
    if (kind == K_HEART) {
      heartPath(c, 0, 2, h * (1 + .09f * fmax2(0, sinf(o.t * 7))) * 1.05f);
      c.fill(o.lit);
    } else if (kind == K_STAR) {
      starPath(c, 0, 0, h * .5f, 5, .52f, -PI_ / 2 + sinf(o.t * 3) * .15f);
      c.fill(o.lit); c.stroke(o.lit, 8);
    } else if (kind == K_SPIRAL) {
      c.path();
      for (int i = 0; i < 60; i++) { float a = i * .27f + o.t * 4 * s, r = 2 + i * .6f; c.lineTo(cosf(a) * r, sinf(a) * r); }
      c.stroke(o.lit, 7);
    } else {
      c.path();
      if (kind == K_ARC_UP) c.arc(0, 14, 25, 25, PI_ * 1.14f, PI_ * 1.86f);
      else c.arc(0, -8, 25, 25, PI_ * .16f, PI_ * .84f);
      c.stroke(o.lit, 12);
    }
    c.restore();
    return;
  }
  h *= 1 - cl * .9f; w *= 1 + cl * .14f;
  c.translate(o.g * 6, o.g2 * 5);
  float r = fmin2(w, h) * .34f;
  c.rrect(-w / 2, -h / 2, w, h, r);
  c.fill(o.lit);
  // fascia scura in basso e riflesso in alto, ritagliati sulla forma dell'occhio
  c.save();
  c.rrect(-w / 2, -h / 2, w, h, r); c.clip();
  c.rrect(-w, h * .24f, w * 2, h, 0); c.fill(mix(o.lit, BLACK, .42f));
  c.rrect(-w, -h * .5f, w * 2, h * .1f, 0); c.fill(mix(o.lit, WHITE, .55f));
  c.restore();
  // palpebre
  c.save();
  c.rrect(-w / 2 - 2, -h / 2 - 2, w + 4, h + 4, 0); c.clip();
  if (lid > .01f || fabsf(p.a) > .02f) {
    c.save();
    c.rotate(-p.a * s);
    c.rrect(-w, -h * 1.7f, w * 2, h * 1.2f + lid * h, 0); c.fill(BLACK);
    c.restore();
  }
  if (low > .02f) { c.ellipse(0, h * (1.04f - low), w * .86f, h * .54f); c.fill(BLACK); }
  c.restore();
  c.restore();
}

static void props(Canvas& c, const FaceIn& o, float sip) {
  const float t = o.t, age = o.age;
  const Col ink = o.lit;
  switch (o.id) {
    case X_INNAMORATO:
      for (int i = 0; i < 7; i++) {
        float u = frac(t * .32f + i * .143f), x = 24 + i * 46 + sinf(t * 2 + i * 2) * 8;
        c.alpha(u < .8f ? 1 : (1 - u) * 5);
        heartPath(c, x, 236 - u * 230, 12 + i % 3 * 6); c.fill(i % 2 ? WHITE : rgb(0xe8265f));
      }
      break;
    case X_TRISTE: {
      float u = modf2(t, 2.6f) / 1.7f;
      if (u < 1) {
        float y = 132 + u * u * 96, s = fmin2(1, u * 5);
        c.path(); c.moveTo(84, y - 15 * s); c.quad(84 + 13 * s, y + 3, 84, y + 10 * s); c.quad(84 - 13 * s, y + 3, 84, y - 15 * s); c.close();
        c.fill(ink);
      }
      break;
    }
    case X_DORME:
      for (int i = 0; i < 3; i++) {
        float u = frac(t * .28f + i / 3.f);
        c.alpha(sinf(u * PI_));
        c.text("z", 226 + u * 46 + sinf(t * 2 + i) * 5, 96 - u * 70, 16 + u * 26, ink, A_CENTER);
      }
      break;
    case X_MUSICA:
      for (int i = 0; i < 5; i++) {
        float u = frac(t * .3f + i * .2f), s = i % 2 ? 1 : -1, x = 160 + s * (112 + u * 34) + sinf(t * 3 + i) * 6, y = 74 - u * 62;
        c.alpha(sinf(u * PI_));
        c.ellipse(x, y, 6.5f, 5); c.fill(ink);
        c.path(); c.moveTo(x + 5, y); c.lineTo(x + 5, y - 22); c.quad(x + 16, y - 17, x + 13, y - 7); c.stroke(ink, 3.5f);
      }
      break;
    case X_ARRABBIATO:
      for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 2; i++) {
          float u = frac(t * 1.1f + i * .5f);
          c.alpha(1 - u);
          c.ellipse(160 + s * (112 + u * 40), 70 - u * 34, 6 + u * 11, 6 + u * 10); c.fill(WHITE);
        }
      break;
    case X_SORPRESO:
      if (age < .7f)
        for (int i = 0; i < 10; i++) {
          float a = PI_ * 1.08f + i * PI_ * .84f / 9, r = 106 + age * 70;
          c.path(); c.moveTo(160 + cosf(a) * r * 1.15f, 120 + sinf(a) * r * .9f); c.lineTo(160 + cosf(a) * (r + 18) * 1.15f, 120 + sinf(a) * (r + 18) * .9f);
          c.stroke(ink, 7);
        }
      break;
    case X_OCCHIOLINO: {
      float u = modf2(age, 3) / .8f;
      if (u < 1) { starPath(c, 278, 62, 4 + sinf(u * PI_) * 20, 4, .28f, u); c.fill(ink); }
      break;
    }
    case X_STORDITO:
      for (int i = 0; i < 4; i++) {
        float a = t * 2.6f + i * PI_ / 2;
        starPath(c, 160 + cosf(a) * 96, 32 + sinf(a) * 13, 9 + sinf(a) * 4); c.fill(ink);
      }
      break;
    case X_FESTA: {
      static const Col pal[5] = {rgb(0xffffff), rgb(0xffe14a), rgb(0x35d6b5), rgb(0x7a3cff), rgb(0xff4f8b)};
      for (int i = 0; i < 30; i++) {
        float vy = .25f + (i * 37 % 17) / 40.f, y = modf2(i * 53 % 240 + t * vy * 170, 262) - 12, x = i * 71 % 330 + sinf(t * 2 + i) * 9;
        float h = 12 * fabsf(cosf(t * 3 + i)) + 1;
        c.save(); c.translate(x, y); c.rotate(modf2(t * (2 + i % 3) + i, 2 * PI_));
        c.rrect(-4, -6, 8, h, 0); c.fill(pal[i % 5]);
        c.restore();
      }
      break;
    }
    case X_CAFFE: {
      c.save();
      c.translate(160, 212 - sip * 48);
      c.rotate(-sip * .16f);
      if (sip < .3f) {
        c.alpha(.75f);
        for (int i = -1; i <= 1; i++) {
          c.path();
          for (int j = 0; j <= 10; j++) c.lineTo(62 + i * 15 + sinf(j * .6f + t * 3 + i) * 4, -8 - j * 3.6f);
          c.stroke(ink, 5);
        }
        c.alpha(1);
        c.translate(62 * (1 - sip), 0);
      }
      c.path(); c.arc(37, 26, 13, 13, -PI_ / 2, PI_ / 2); c.stroke(ink, 9);
      c.rrect(-36, 0, 72, 58, 14); c.fill(ink);
      c.ellipse(0, 5, 29, 5); c.fill(BLACK);
      heartPath(c, 0, 30, 20); c.fill(rgb(0xff4f6d));
      c.restore();
      break;
    }
    default: break;
  }
  c.alpha(1);
}

void drawFace(Canvas& c, const FaceIn& o) {
  const Pose& p = *o.p;
  const float t = o.t;
  const int id = o.id;
  EyeKind kl = EXPR[id].kl, kr = EXPR[id].kr;
  float dy = sinf(t * 1.7f) * 2.2f, dx = 0, ti = p.ti, cl = o.cl, mo = p.mo, mw = p.mw, sip = 0;
  const float beat = t * 1.2f * PI_;      // 72 BPM: un cenno per battito
  switch (id) {
    case X_MUSICA: dy -= fabsf(sinf(beat)) * 9; ti += sinf(beat) * .07f; break;
    case X_ARRABBIATO: dx = sinf(t * 47) * 1.8f; dy += cosf(t * 39) * 1.2f; break;
    case X_STORDITO: ti += sinf(t * 2.2f) * .12f; dx = cosf(t * 2.2f) * 7; break;
    case X_FESTA: dy -= fabsf(sinf(t * 6)) * 10; ti += sinf(t * 6) * .05f; break;
    case X_DORME: dy = sinf(t * 1.1f) * 5; mo *= .8f + .5f * sinf(t * 1.1f); break;
    case X_FELICE: dy -= fabsf(sinf(t * 4.2f)) * 4; break;
    case X_SORPRESO: dy -= 22 * expf(-o.age * 5) * fabsf(sinf(o.age * 11)); break;
    case X_CAFFE: {
      float u = modf2(t, 6) / 6;
      sip = u > .45f && u < .8f ? fmin2(1, fmin2((u - .45f) * 16, (.8f - u) * 16)) : 0;
      if (sip > .5f) kl = kr = K_ARC_UP;
      cl = fmax2(cl, sip > .5f ? (1 - sip) * 2 : sip * 2);
      break;
    }
    default: break;
  }
  c.save();
  c.translate(160 + o.g * 9 + dx, 120 + o.g2 * 7 + dy - o.lift);
  c.rotate(ti);
  eye(c, -1, o, kl, cl);
  eye(c, 1, o, kr, cl);

  if (p.bv > .05f)
    for (int s = -1; s <= 1; s += 2) {
      float hh = s < 0 ? p.h : p.h2;
      c.save();
      c.translate(s * 58 + o.g * 6, -14 - hh / 2 - 15 + (s < 0 ? p.by : p.by2) + cl * 6);
      c.rotate(-p.ba * s);
      c.path(); c.moveTo(-21 * p.bv, 0); c.lineTo(21 * p.bv, 0); c.stroke(o.lit, 9 * p.bv);
      c.restore();
    }

  // bocca
  c.save();
  c.translate(o.g * 5, 58);
  if (sip > .5f) {
  } else if (id == X_STORDITO) {
    c.path();
    for (int i = 0; i <= 26; i++) c.lineTo(-mw / 2 + i * mw / 26, sinf(i * .75f + t * 5) * 5);
    c.stroke(o.lit, 7);
  } else if (mo > .08f) {
    if (fabsf(p.mc) < .3f) { c.ellipse(0, 4, mw / 2, 5 + mo * 17); c.fill(o.lit); }
    else {
      auto shape = [&] {
        c.path(); c.moveTo(-mw / 2, -2);
        c.quad(0, mw * .12f * p.mc, mw / 2, -2);
        c.quad(mw * .42f, 10 + mo * 34, 0, 12 + mo * 34);
        c.quad(-mw * .42f, 10 + mo * 34, -mw / 2, -2);
        c.close();
      };
      shape(); c.fill(o.lit); c.stroke(o.lit, 5);
      c.save(); shape(); c.clip();
      c.ellipse(0, 18 + mo * 30, mw * .3f, 12); c.fill(BLACK);
      c.restore();
    }
  } else {
    c.path(); c.moveTo(-mw / 2, -p.mc * 4); c.quad(0, p.mc * mw * .5f, mw / 2, -p.mc * 4); c.stroke(o.lit, 7);
  }
  c.restore();

  // accessori attaccati alla testa
  if (id == X_CONCENTRATO) {
    for (int s = -1; s <= 1; s += 2) { c.rrect(s * 58 - 46, -60, 92, 92, 34); c.stroke(o.lit, 6); }
    c.path(); c.arc(0, -14, 14, 14, PI_ * 1.15f, PI_ * 1.85f); c.stroke(o.lit, 6);
    float u = modf2(t, 5) / .7f;
    if (u < 1)
      for (int s = -1; s <= 1; s += 2) {      // riflesso che attraversa le lenti
        c.save();
        c.rrect(s * 58 - 43, -57, 86, 86, 30); c.clip();
        c.translate(-150 + u * 320, -14); c.rotate(.4f); c.alpha(.533f);
        c.rrect(-10, -90, 20, 180, 0); c.fill(WHITE);
        c.rrect(18, -90, 7, 180, 0); c.fill(WHITE);
        c.restore();
      }
  }
  if (id == X_MUSICA) {
    c.path(); c.arc(0, -6, 124, 100, PI_ * 1.03f, PI_ * 1.97f); c.stroke(o.lit, 11);
    for (int s = -1; s <= 1; s += 2) {
      c.rrect(s * 126 - 15, -38, 30, 66, 13); c.fill(rgb(0xff4fa3));
      c.rrect(s * 113 - 6, -32, 12, 54, 6); c.fill(o.lit);
    }
  }
  if (id == X_FESTA) {
    c.save();
    c.translate(42, -64); c.rotate(.22f);
    c.path(); c.moveTo(-25, 4); c.lineTo(25, 4); c.lineTo(0, -46); c.close(); c.fill(rgb(0x7a3cff));
    static const int8_t P[3][2] = {{-9, -6}, {8, -10}, {-1, -24}};
    for (auto& q : P) { c.ellipse(q[0], q[1], 4, 4); c.fill(rgb(0xffe14a)); }
    c.ellipse(0, -47, 8, 8); c.fill(WHITE);
    c.restore();
  }
  c.restore();
  if (!o.bare) props(c, o, sip);
}

void drawMini(Canvas& c, float x, float y, float s, int id, float t, MiniAcc acc) {
  const Expr& e = EXPR[id];
  c.save();
  c.translate(x, y + sinf(t * 2) * 2);
  c.scale(s, s);
  c.rrect(-146, -104, 292, 330, 78); c.fill(BLACK); c.stroke(e.lit, 9);
  c.save();
  c.translate(-160, -120);
  FaceIn in;
  in.p = &e.p; in.id = id; in.lit = e.lit; in.t = t; in.age = 9;
  in.g = sinf(t * .7f) * .5f; in.g2 = 0; in.cl = modf2(t, 3.7f) < .14f ? 1 : 0; in.bare = true;
  drawFace(c, in);
  c.restore();
  if (acc == M_SUN) {
    for (int k = -1; k <= 1; k += 2) { c.rrect(k * 58 - 46, -52, 92, 66, 24); c.fill(rgb(0x17102e)); c.stroke(e.lit, 6); }
    c.rrect(-14, -40, 28, 12, 0); c.fill(e.lit);
    c.alpha(.4f);
    for (int k = -1; k <= 1; k += 2) { c.rrect(k * 58 - 32, -42, 22, 10, 5); c.fill(WHITE); }
    c.alpha(1);
  } else if (acc == M_SCARF) {
    c.rrect(-152, 88, 304, 42, 20); c.fill(rgb(0xe8324f));
    c.rrect(56, 96, 46, 90, 14); c.fill(rgb(0xe8324f));
  } else if (acc == M_UMBRELLA) {
    c.save();
    c.translate(0, -104);
    c.path(); c.moveTo(0, 0); c.lineTo(0, -46); c.stroke(WHITE, 11);
    c.path(); c.arc(0, -30, 176, 176, PI_, 2 * PI_);
    for (int i = 0; i < 4; i++) c.arc(132 - i * 88, -30, 44, 44, 0, -PI_);
    c.close(); c.fill(rgb(0xff4f6d));
    c.restore();
  }
  c.restore();
}
