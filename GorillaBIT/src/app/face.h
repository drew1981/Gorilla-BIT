// La faccia di BIT, stile Neon: occhi luminosi su nero, il colore segue l'umore.
#pragma once
#include "../core/canvas.h"

enum ExprId { X_NORMALE = 0, X_FELICE, X_OCCHIOLINO, X_INNAMORATO, X_TIMIDO, X_SORPRESO, X_SOSPETTOSO, X_ARRABBIATO, X_TRISTE,
              X_DORME, X_CONCENTRATO, X_MUSICA, X_CAFFE, X_STORDITO, X_FESTA, NEXPR };
enum EyeKind : uint8_t { K_EYE = 0, K_ARC_UP, K_ARC_DOWN, K_HEART, K_STAR, K_SPIRAL };

// larghezza e altezza dei due occhi, palpebre alte (t) e loro angolo (a), palpebre basse (b), pupilla, sopracciglia
// (bv visibili, by/by2 altezza, ba angolo), bocca (mw larga, mc curva, mo aperta), guance, inclinazione, sguardo
struct Pose {
  float w, h, w2, h2, t1, t2, a, b1, b2, pu, bv, by, ba, by2, mw, mc, mo, ck, ti, gx, gy;
  static const int N = 21;
  float& operator[](int i) { return (&w)[i]; }
  float operator[](int i) const { return (&w)[i]; }
};
struct Expr { const char* name; Pose p; EyeKind kl, kr; Col lit; };
extern const Expr EXPR[NEXPR];

struct FaceIn {
  const Pose* p;
  int id;
  Col lit;
  float t, age;          // secondi: tempo che scorre, tempo dall'inizio dell'espressione
  float g, g2, cl;       // sguardo -1..1, palpebre chiuse 0..1
  float lift = 0;        // la faccia sale per lasciare posto al fumetto
  bool bare = false;     // senza coriandoli, cuori e simili
};
void drawFace(Canvas& c, const FaceIn& in);

// BIT in piccolo, affacciato sulle altre pagine
enum MiniAcc { M_NONE = 0, M_SUN, M_UMBRELLA, M_SCARF };
void drawMini(Canvas& c, float x, float y, float s, int id, float t, MiniAcc acc);

static const Col BLACK = rgb(0x06040e), WHITE = rgb(0xffffff);
