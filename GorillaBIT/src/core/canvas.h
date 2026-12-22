// Tela vettoriale per schermi senza memoria di quadro.
// Le funzioni registrano forme (come il canvas del browser); lines() le disegna poi una striscia alla volta,
// con i bordi sfumati. Non dipende dall'hardware, cosi' si prova anche sul PC.
#pragma once
#include <stdint.h>
#include <math.h>

struct Col { uint8_t r, g, b; };
constexpr Col rgb(uint32_t h) { return Col{(uint8_t)(h >> 16), (uint8_t)(h >> 8), (uint8_t)h}; }
static inline Col mix(Col a, Col b, float k) {
  return Col{(uint8_t)(a.r + (b.r - a.r) * k), (uint8_t)(a.g + (b.g - a.g) * k), (uint8_t)(a.b + (b.b - a.b) * k)};
}
enum Align { A_LEFT = 0, A_CENTER, A_RIGHT };

class Canvas {
 public:
  static const int W = 320, H = 240;
  static const int MAXV = 1800, MAXC = 200, MAXCMD = 200, MAXT = 320, MAXE = 320, MAXP = 200, MAXSUB = 6;

  void begin(Col bg);
  void save();
  void restore();
  void translate(float x, float y);
  void rotate(float a);
  void scale(float x, float y);
  void alpha(float a) { st.al = a < 0 ? 0 : a > 1 ? 1 : a; }

  void path();                                  // nuovo tracciato
  void moveTo(float x, float y);
  void lineTo(float x, float y);
  void quad(float cx, float cy, float x, float y);
  void cubic(float ax, float ay, float bx, float by, float x, float y);
  void arc(float x, float y, float rx, float ry, float a0, float a1);   // prosegue il tracciato
  void close();
  void ellipse(float x, float y, float rx, float ry);                   // nuovo tracciato
  void rrect(float x, float y, float w, float h, float r);              // nuovo tracciato

  void fill(Col c);
  void stroke(Col c, float width);              // estremita' e angoli tondi
  void clip();                                  // le forme seguenti restano dentro il tracciato, fino a restore()

  // testo in coordinate dello schermo (le trasformazioni non contano)
  void text(const char* s, float x, float y, float size, Col c, Align al = A_LEFT);
  static float textWidth(const char* s, float size);

  // matrice di punti quadrati (codice QR): bit(x, y) e' chiesto durante il disegno
  void dots(float x, float y, int n, int px, Col c, bool (*bit)(int, int));

  // disegna le righe y0..y0+h-1 in buf (RGB565 con i byte gia' scambiati per il display)
  void lines(int y0, int h, uint16_t* buf);

  // riempimento massimo raggiunto e forme perse (diagnostica)
  int usedV = 0, usedCmd = 0, usedC = 0, usedT = 0, usedE = 0;
  bool overflow = false;

 private:
  struct State { float a, b, c, d, e, f, al; int16_t clip; };
  struct Vtx { int16_t x, y; };                 // sedicesimi di pixel
  struct Cmd {
    uint8_t type, al;
    Col col;
    int16_t clip;
    uint16_t c0, c1;                            // contorni (o testo / punti)
    int16_t x0, y0, x1, y1;                     // riquadro in pixel
    float tx, ty, ts;                           // testo: penna e corpo
    bool (*bit)(int, int);
  };
  struct Edge { float x, y0, y1, k, dir; };

  State st, stack[10];
  int sp = 0;
  Vtx v[MAXV];
  uint16_t cs[MAXC + 1];                        // inizio di ogni contorno; cs[nc] = fine dell'ultimo
  Cmd cmd[MAXCMD];
  char txt[MAXT];
  int nv = 0, nc = 0, ncmd = 0, nt = 0;
  uint16_t bg565 = 0;

  // tracciato in costruzione, in coordinate locali
  float px[MAXP], py[MAXP];
  uint16_t sub[MAXSUB + 1];
  bool closed[MAXSUB];
  int np = 0, ns = 0;

  Edge ed[MAXE], edc[MAXE / 2];
  float acc[W + 3];
  uint8_t cclip[W];

  void pt(float x, float y);
  float devScale() const { return sqrtf(fabsf(st.a * st.d - st.b * st.c)); }
  void emit(float x, float y);
  void endContour(int start);
  void outline(const float* X, const float* Y, int n, float hw);
  Cmd* add(uint8_t type, Col c);
  void bounds(Cmd* c);
  int gather(int c0, int c1, float y0, float y1, Edge* out, int cap);
  void sweep(const Edge* e, int n, int y, int x0, int x1);
  void rows(const Edge* e, int n, const Cmd& c, int x0, int x1, int ya, int yb, int y0, uint16_t* buf);
  void drawText(const Cmd& c, int y0, int h, uint16_t* buf);
};

// forme ricorrenti
void heartPath(Canvas& c, float x, float y, float s);
void starPath(Canvas& c, float x, float y, float r, int n = 5, float k = .5f, float rot = -1.5707963f);
