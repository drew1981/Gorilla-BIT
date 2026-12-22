#include "canvas.h"
#include <string.h>
#include "font_fredoka.h"

static const float PI_ = 3.14159265f;
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static inline uint16_t to565(Col c) { return (uint16_t)(((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3)); }

enum { T_FILL = 0, T_CLIP, T_TEXT, T_DOTS };

// ---------------- registrazione ----------------
void Canvas::begin(Col bg) {
  if (nv > usedV) usedV = nv;
  if (ncmd > usedCmd) usedCmd = ncmd;
  if (nc > usedC) usedC = nc;
  if (nt > usedT) usedT = nt;
  nv = nc = ncmd = nt = sp = np = ns = 0;
  cs[0] = 0;
  st = State{1, 0, 0, 1, 0, 0, 1, -1};
  bg565 = to565(bg);
}
void Canvas::save() { if (sp < 10) stack[sp++] = st; else overflow = true; }
void Canvas::restore() { if (sp > 0) st = stack[--sp]; }
void Canvas::translate(float x, float y) { st.e += st.a * x + st.c * y; st.f += st.b * x + st.d * y; }
void Canvas::rotate(float r) {
  float s = sinf(r), k = cosf(r), a = st.a, b = st.b;
  st.a = a * k + st.c * s; st.b = b * k + st.d * s;
  st.c = st.c * k - a * s; st.d = st.d * k - b * s;
}
void Canvas::scale(float x, float y) { st.a *= x; st.b *= x; st.c *= y; st.d *= y; }

void Canvas::path() { np = ns = 0; }
void Canvas::pt(float x, float y) {
  if (np >= MAXP || !ns) { overflow = overflow || ns; return; }
  px[np] = x; py[np] = y; np++;
  sub[ns] = np;
}
void Canvas::moveTo(float x, float y) {
  if (ns >= MAXSUB) { overflow = true; return; }
  sub[ns] = np; closed[ns] = false; ns++;
  sub[ns] = np;
  pt(x, y);
}
void Canvas::lineTo(float x, float y) { if (!ns) moveTo(x, y); else pt(x, y); }
void Canvas::quad(float cx, float cy, float x, float y) {
  if (!np) return;
  float ax = px[np - 1], ay = py[np - 1];
  float len = (fabsf(cx - ax) + fabsf(cy - ay) + fabsf(x - cx) + fabsf(y - cy)) * devScale();
  int n = clampi((int)(2 + sqrtf(len)), 3, 12);
  for (int i = 1; i <= n; i++) {
    float t = (float)i / n, u = 1 - t;
    pt(u * u * ax + 2 * u * t * cx + t * t * x, u * u * ay + 2 * u * t * cy + t * t * y);
  }
}
void Canvas::cubic(float bx, float by, float cx, float cy, float x, float y) {
  if (!np) return;
  float ax = px[np - 1], ay = py[np - 1];
  float len = (fabsf(bx - ax) + fabsf(by - ay) + fabsf(cx - bx) + fabsf(cy - by) + fabsf(x - cx) + fabsf(y - cy)) * devScale();
  int n = clampi((int)(3 + sqrtf(len)), 4, 14);
  for (int i = 1; i <= n; i++) {
    float t = (float)i / n, u = 1 - t, p = u * u * u, q = 3 * u * u * t, r = 3 * u * t * t, s = t * t * t;
    pt(p * ax + q * bx + r * cx + s * x, p * ay + q * by + r * cy + s * y);
  }
}
void Canvas::arc(float x, float y, float rx, float ry, float a0, float a1) {
  float r = (rx > ry ? rx : ry) * devScale();
  int full = clampi((int)(8 + 2.6f * sqrtf(r)), 10, 44);
  int n = clampi((int)ceilf(full * fabsf(a1 - a0) / (2 * PI_)), 3, 44);
  for (int i = 0; i <= n; i++) {
    float a = a0 + (a1 - a0) * i / n;
    float X = x + cosf(a) * rx, Y = y + sinf(a) * ry;
    if (!ns) moveTo(X, Y); else pt(X, Y);
  }
}
void Canvas::close() { if (ns) closed[ns - 1] = true; }
void Canvas::ellipse(float x, float y, float rx, float ry) {
  path();
  if (rx < 0) rx = 0;
  if (ry < 0) ry = 0;
  arc(x, y, rx, ry, 0, 2 * PI_);
  close();
}
void Canvas::rrect(float x, float y, float w, float h, float r) {
  path();
  if (w < 0) w = 0;
  if (h < 0) h = 0;
  r = clampf(r, 0, (w < h ? w : h) / 2);
  if (r < .3f) { moveTo(x, y); lineTo(x + w, y); lineTo(x + w, y + h); lineTo(x, y + h); close(); return; }
  arc(x + w - r, y + r, r, r, -PI_ / 2, 0);
  arc(x + w - r, y + h - r, r, r, 0, PI_ / 2);
  arc(x + r, y + h - r, r, r, PI_ / 2, PI_);
  arc(x + r, y + r, r, r, PI_, PI_ * 1.5f);
  close();
}

void Canvas::emit(float x, float y) {
  if (nv >= MAXV) { overflow = true; return; }
  float X = st.a * x + st.c * y + st.e, Y = st.b * x + st.d * y + st.f;
  v[nv].x = (int16_t)lrintf(clampf(X, -1900, 1900) * 16);
  v[nv].y = (int16_t)lrintf(clampf(Y, -1900, 1900) * 16);
  nv++;
}
void Canvas::endContour(int start) {
  if (nv - start < 3 || nc >= MAXC) { if (nc >= MAXC) overflow = true; nv = start; return; }
  cs[nc] = start; nc++; cs[nc] = nv;
}
Canvas::Cmd* Canvas::add(uint8_t type, Col c) {
  if (ncmd >= MAXCMD) { overflow = true; return nullptr; }
  Cmd* m = &cmd[ncmd++];
  m->type = type; m->al = (uint8_t)lrintf(st.al * 255); m->col = c; m->clip = st.clip;
  m->c0 = m->c1 = nc; m->bit = nullptr;
  return m;
}
void Canvas::bounds(Cmd* c) {
  c->c1 = nc;
  if (c->c1 == c->c0) { ncmd--; return; }
  int a = 32767, b = 32767, x = -32768, y = -32768;
  for (int i = cs[c->c0]; i < cs[c->c1]; i++) {
    if (v[i].x < a) a = v[i].x;
    if (v[i].x > x) x = v[i].x;
    if (v[i].y < b) b = v[i].y;
    if (v[i].y > y) y = v[i].y;
  }
  c->x0 = a >> 4; c->y0 = b >> 4; c->x1 = (x + 15) >> 4; c->y1 = (y + 15) >> 4;
  // fuori dallo schermo o trasparente: non serve (un ritaglio invece resta, anche vuoto)
  if (c->type == T_FILL && (c->x1 <= 0 || c->y1 <= 0 || c->x0 >= W || c->y0 >= H || !c->al)) { nc = c->c0; nv = cs[nc]; ncmd--; }
}
void Canvas::fill(Col col) {
  Cmd* c = add(T_FILL, col);
  if (!c) return;
  for (int s = 0; s < ns; s++) {
    int a = nv;
    for (int i = sub[s]; i < sub[s + 1]; i++) emit(px[i], py[i]);
    endContour(a);
  }
  bounds(c);
}
void Canvas::clip() {
  Cmd* c = add(T_CLIP, Col{0, 0, 0});
  if (!c) return;
  for (int s = 0; s < ns; s++) {
    int a = nv;
    for (int i = sub[s]; i < sub[s + 1]; i++) emit(px[i], py[i]);
    endContour(a);
  }
  int i = ncmd - 1;
  bounds(c);
  st.clip = ncmd > i ? i : st.clip;
}

// contorno di un tratto: bordo sinistro, estremita' tonda, bordo destro, estremita' tonda
void Canvas::outline(const float* X, const float* Y, int n, float hw) {
  int start = nv, k = clampi((int)(2 + hw * devScale() * .7f), 3, 9);
  if (n == 1) {
    for (int i = 0; i < 2 * k; i++) emit(X[0] + cosf(i * PI_ / k) * hw, Y[0] + sinf(i * PI_ / k) * hw);
    endContour(start);
    return;
  }
  auto dir = [&](int i, float& dx, float& dy) {
    float ax = 0, ay = 0;
    for (int j = i - 1; j <= i; j++) {
      if (j < 0 || j + 1 >= n) continue;
      float ex = X[j + 1] - X[j], ey = Y[j + 1] - Y[j], l = sqrtf(ex * ex + ey * ey);
      ax += ex / l; ay += ey / l;
    }
    float l = sqrtf(ax * ax + ay * ay);
    dx = ax / l; dy = ay / l;
  };
  float dx, dy;
  for (int i = 0; i < n; i++) { dir(i, dx, dy); emit(X[i] + dy * hw, Y[i] - dx * hw); }
  dir(n - 1, dx, dy);
  float a = atan2f(-dx, dy);
  for (int i = 1; i < k; i++) emit(X[n - 1] + cosf(a + i * PI_ / k) * hw, Y[n - 1] + sinf(a + i * PI_ / k) * hw);
  for (int i = n - 1; i >= 0; i--) { dir(i, dx, dy); emit(X[i] - dy * hw, Y[i] + dx * hw); }
  dir(0, dx, dy);
  a = atan2f(dx, -dy);
  for (int i = 1; i < k; i++) emit(X[0] + cosf(a + i * PI_ / k) * hw, Y[0] + sinf(a + i * PI_ / k) * hw);
  endContour(start);
}
void Canvas::stroke(Col col, float width) {
  Cmd* c = add(T_FILL, col);
  if (!c) return;
  static float X[MAXP + 2], Y[MAXP + 2];
  for (int s = 0; s < ns; s++) {
    int n = 0;
    auto push = [&](float x, float y) {
      if (n && fabsf(x - X[n - 1]) + fabsf(y - Y[n - 1]) < .02f) return;
      X[n] = x; Y[n] = y; n++;
    };
    for (int i = sub[s]; i < sub[s + 1]; i++) push(px[i], py[i]);
    if (closed[s] && n > 1) push(px[sub[s]], py[sub[s]]);
    // agli angoli vivi il tratto si spezza: le estremita' tonde fanno da giunto
    int a = 0;
    for (int i = 1; i < n - 1; i++) {
      float ux = X[i] - X[i - 1], uy = Y[i] - Y[i - 1], wx = X[i + 1] - X[i], wy = Y[i + 1] - Y[i];
      float d = (ux * wx + uy * wy) / sqrtf((ux * ux + uy * uy) * (wx * wx + wy * wy));
      if (d < .72f) { outline(X + a, Y + a, i - a + 1, width / 2); a = i; }
    }
    if (n) outline(X + a, Y + a, n - a, width / 2);
  }
  bounds(c);
}

// ---------------- testo ----------------
static uint32_t nextChar(const char*& s) {      // UTF-8
  uint8_t c = (uint8_t)*s++;
  if (c < 0x80) return c;
  int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1;
  uint32_t u = c & (0x3F >> n);
  while (n-- && (*s & 0xC0) == 0x80) u = (u << 6) | (*s++ & 0x3F);
  return u;
}
static const FGlyph* glyph(uint32_t u) {
  int a = 0, b = (int)(sizeof(FGLYPHS) / sizeof(FGLYPHS[0])) - 1;
  while (a <= b) {
    int m = (a + b) / 2;
    if (FGLYPHS[m].code == u) return &FGLYPHS[m];
    if (FGLYPHS[m].code < u) a = m + 1; else b = m - 1;
  }
  return nullptr;
}
float Canvas::textWidth(const char* s, float size) {
  int w = 0;
  while (*s) { const FGlyph* g = glyph(nextChar(s)); if (g) w += g->adv; }
  return w * size / 1000;
}
void Canvas::text(const char* s, float x, float y, float size, Col col, Align al) {
  int len = (int)strlen(s) + 1;
  if (nt + len > MAXT) { overflow = true; return; }
  float w = textWidth(s, size);
  if (al == A_CENTER) x -= w / 2;
  if (al == A_RIGHT) x -= w;
  Cmd* c = add(T_TEXT, col);
  if (!c) return;
  c->c0 = nt;
  memcpy(txt + nt, s, len);
  nt += len;
  c->tx = x; c->ty = y; c->ts = size / 1000;
  c->x0 = (int16_t)floorf(x - 2); c->x1 = (int16_t)ceilf(x + w + 2);
  c->y0 = (int16_t)floorf(y - size); c->y1 = (int16_t)ceilf(y + size * .3f);
}
void Canvas::dots(float x, float y, int n, int p, Col col, bool (*bit)(int, int)) {
  Cmd* c = add(T_DOTS, col);
  if (!c) return;
  c->x0 = (int16_t)x; c->y0 = (int16_t)y; c->x1 = (int16_t)(x + n * p); c->y1 = (int16_t)(y + n * p);
  c->c0 = n; c->c1 = p; c->bit = bit;
}

// ---------------- resa ----------------
// Copertura esatta per riga: ogni lato aggiunge la sua area con segno, la somma da sinistra a destra da' il
// riempimento. Le parti sovrapposte dello stesso tracciato non si sommano oltre 1.
int Canvas::gather(int c0, int c1, float y0, float y1, Edge* out, int cap) {
  int n = 0;
  for (int c = c0; c < c1; c++) {
    int a = cs[c], b = cs[c + 1], j = b - 1;
    for (int i = a; i < b; j = i++) {
      int ya = v[j].y, yb = v[i].y;
      if (ya == yb) continue;
      int xa = v[j].x, xb = v[i].x;
      float dir = 1;
      if (ya > yb) { int t = ya; ya = yb; yb = t; t = xa; xa = xb; xb = t; dir = -1; }
      float fa = ya * .0625f, fb = yb * .0625f;
      if (fb <= y0 || fa >= y1) continue;
      if (n >= cap) { overflow = true; return n; }
      out[n++] = Edge{xa * .0625f, fa, fb, (float)(xb - xa) / (yb - ya), dir};
    }
  }
  return n;
}
void Canvas::sweep(const Edge* e, int n, int y, int x0, int x1) {
  memset(acc + x0, 0, sizeof(float) * (x1 - x0 + 3));
  const float lo = x0, hi = x1;
  for (; n--; e++) {
    float ya = e->y0 > y ? e->y0 : y, yb = e->y1 < y + 1 ? e->y1 : y + 1;
    if (yb <= ya) continue;
    float d = (yb - ya) * e->dir, a = e->x + (ya - e->y0) * e->k, b = e->x + (yb - e->y0) * e->k;
    if (a > b) { float t = a; a = b; b = t; }
    a = a < lo ? lo : a > hi ? hi : a;
    b = b < lo ? lo : b > hi ? hi : b;
    int i = (int)a, k = (int)b;
    if (k == i) {
      float m = (a + b) * .5f - i;
      acc[i] += d * (1 - m); acc[i + 1] += d * m;
    } else {
      float s = 1 / (b - a), af = i + 1 - a, bf = b - k;
      float first = .5f * s * af * af, last = .5f * s * bf * bf;
      acc[i] += d * first;
      // area accumulata fino alla fine di ogni pixel; si scrive la differenza
      float prev = first;
      for (int x = i + 1; x < k; x++) { float full = s * (af + (x - i - 1) + .5f); acc[x] += d * (full - prev); prev = full; }
      float upTo = 1 - last;             // copertura del pixel k
      acc[k] += d * (upTo - prev);
      acc[k + 1] += d * last;
    }
  }
}
static inline uint16_t blend565(uint16_t dst, uint32_t fg, uint32_t a32) {
  uint32_t bg = ((uint32_t)dst | ((uint32_t)dst << 16)) & 0x07E0F81Fu;
  uint32_t r = (bg + (((fg - bg) * a32) >> 5)) & 0x07E0F81Fu;
  return (uint16_t)(r | (r >> 16));
}
void Canvas::rows(const Edge* e, int n, const Cmd& c, int x0, int x1, int ya, int yb, int y0, uint16_t* buf) {
  if (x0 < 0) x0 = 0;
  if (x1 > W) x1 = W;
  int nclip = 0;
  if (c.clip >= 0) {
    const Cmd& k = cmd[c.clip];
    if (k.x0 > x0) x0 = k.x0;
    if (k.x1 < x1) x1 = k.x1;
    if (k.y0 > ya) ya = k.y0;
    if (k.y1 < yb) yb = k.y1;
    if (x0 < x1 && ya < yb) nclip = gather(k.c0, k.c1, ya, yb, edc, MAXE / 2);
  }
  if (x0 >= x1 || ya >= yb || !n) return;
  if (n > usedE) usedE = n;
  uint16_t solid = to565(c.col);
  uint32_t fg = ((uint32_t)solid | ((uint32_t)solid << 16)) & 0x07E0F81Fu;
  float al = c.al * (32.f / 255.f);
  for (int y = ya; y < yb; y++) {
    if (c.clip >= 0) {
      sweep(edc, nclip, y, x0, x1);
      float s = 0;
      for (int x = x0; x < x1; x++) { s += acc[x]; float q = fabsf(s); cclip[x] = q > 1 ? 255 : (uint8_t)(q * 255 + .5f); }
    }
    sweep(e, n, y, x0, x1);
    uint16_t* d = buf + (y - y0) * W;
    float s = 0;
    for (int x = x0; x < x1;) {
      s += acc[x];
      float q = fabsf(s);
      if (q > 1) q = 1;
      int r = x + 1;
      while (r < x1 && acc[r] == 0) r++;   // tratto con la stessa copertura
      if (q > .012f) {
        if (c.clip >= 0) {
          for (; x < r; x++) { uint32_t a = (uint32_t)(q * al * cclip[x] * (1.f / 255.f) + .5f); if (a >= 32) d[x] = solid; else if (a) d[x] = blend565(d[x], fg, a); }
        } else {
          uint32_t a = (uint32_t)(q * al + .5f);
          if (a >= 32) for (; x < r; x++) d[x] = solid;
          else if (a) for (; x < r; x++) d[x] = blend565(d[x], fg, a);
        }
      }
      x = r;
    }
  }
}
void Canvas::drawText(const Cmd& c, int y0, int h, uint16_t* buf) {
  const char* s = txt + c.c0;
  float X = c.tx, k = c.ts, Y = c.ty;
  int steps = k > .04f ? 5 : k > .022f ? 4 : 3;
  while (*s) {
    const FGlyph* g = glyph(nextChar(s));
    if (!g) continue;
    float adv = g->adv * k;
    if (g->ne && X < W && X + adv > -4) {
      int n = 0, p = g->p0;
      float ymin = 1e9f, ymax = -1e9f, xmin = 1e9f, xmax = -1e9f;
      auto line = [&](float ax, float ay, float bx, float by) {
        if (ax < xmin) xmin = ax;
        if (ax > xmax) xmax = ax;
        if (ay < ymin) ymin = ay;
        if (ay > ymax) ymax = ay;
        if (ay == by) return;
        float dir = 1;
        if (ay > by) { float t = ay; ay = by; by = t; t = ax; ax = bx; bx = t; dir = -1; }
        if (by <= y0 || ay >= y0 + h) return;
        if (n >= MAXE) { overflow = true; return; }
        ed[n++] = Edge{ax, ay, by, (bx - ax) / (by - ay), dir};
      };
      for (int q = 0; q < g->ne; q++) {
        int end = FENDS[g->e0 + q], m = end - p + 1;
        auto P = [&](int i, float& x, float& y) { const int16_t* f = FPTS[p + (i % m)]; x = X + (f[0] >> 1) * k; y = Y + f[1] * k; return f[0] & 1; };
        // si parte da un punto sulla curva (o dal punto medio tra due di controllo)
        float ax, ay, bx, by, sx, sy;
        int i0 = 0;
        while (i0 < m && !(FPTS[p + i0][0] & 1)) i0++;
        if (i0 == m) { P(0, ax, ay); P(1, bx, by); sx = (ax + bx) / 2; sy = (ay + by) / 2; i0 = 0; }
        else P(i0, sx, sy);
        float cx = sx, cy = sy, qx = 0, qy = 0;
        bool have = false;
        auto curve = [&](float tx, float ty) {
          float ox = cx, oy = cy;
          for (int j = 1; j <= steps; j++) {
            float t = (float)j / steps, u = 1 - t, nx = u * u * ox + 2 * u * t * qx + t * t * tx, ny = u * u * oy + 2 * u * t * qy + t * t * ty;
            line(cx, cy, nx, ny); cx = nx; cy = ny;
          }
        };
        for (int i = 1; i <= m; i++) {
          float x, y;
          bool on = P(i0 + i, x, y);
          if (i == m) { x = sx; y = sy; on = true; }
          if (on) { if (have) curve(x, y); else { line(cx, cy, x, y); cx = x; cy = y; } have = false; }
          else { if (have) curve((qx + x) / 2, (qy + y) / 2); qx = x; qy = y; have = true; }
        }
        p = end + 1;
      }
      int a = (int)floorf(ymin), b = (int)ceilf(ymax);
      if (a < y0) a = y0;
      if (b > y0 + h) b = y0 + h;
      if (a < b) rows(ed, n, c, (int)floorf(xmin), (int)ceilf(xmax) + 1, a, b, y0, buf);
    }
    X += adv;
  }
}
void Canvas::lines(int y0, int h, uint16_t* buf) {
  for (int i = 0; i < W * h; i++) buf[i] = bg565;
  for (int i = 0; i < ncmd; i++) {
    const Cmd& c = cmd[i];
    if (c.type == T_CLIP || c.y1 <= y0 || c.y0 >= y0 + h || !c.al) continue;
    if (c.type == T_TEXT) { drawText(c, y0, h, buf); continue; }
    int a = c.y0 > y0 ? c.y0 : y0, b = c.y1 < y0 + h ? c.y1 : y0 + h;
    if (c.type == T_DOTS) {
      uint16_t col = to565(c.col);
      for (int y = a; y < b; y++)
        for (int m = 0; m < c.c0; m++)
          if (c.bit(m, (y - c.y0) / c.c1))
            for (int p = 0; p < c.c1; p++) { int x = c.x0 + m * c.c1 + p; if (x >= 0 && x < W) buf[(y - y0) * W + x] = col; }
      continue;
    }
    int n = gather(c.c0, c.c1, a, b, ed, MAXE);
    rows(ed, n, c, c.x0, c.x1 + 1, a, b, y0, buf);
  }
  for (int i = 0; i < W * h; i++) buf[i] = (uint16_t)((buf[i] >> 8) | (buf[i] << 8));
}

// ---------------- forme ----------------
void heartPath(Canvas& c, float x, float y, float s) {
  c.path();
  c.moveTo(x, y + s * .48f);
  c.cubic(x - s * .72f, y + s * .02f, x - s * .5f, y - s * .5f, x - s * .22f, y - s * .46f);
  c.quad(x - s * .04f, y - s * .44f, x, y - s * .22f);
  c.quad(x + s * .04f, y - s * .44f, x + s * .22f, y - s * .46f);
  c.cubic(x + s * .5f, y - s * .5f, x + s * .72f, y + s * .02f, x, y + s * .48f);
  c.close();
}
void starPath(Canvas& c, float x, float y, float r, int n, float k, float rot) {
  c.path();
  for (int i = 0; i < n * 2; i++) {
    float a = rot + i * PI_ / n, q = i % 2 ? r * k : r;
    c.lineTo(x + cosf(a) * q, y + sinf(a) * q);
  }
  c.close();
}
