// Filtro del touch resistivo: dai campioni grezzi (presi ogni 15 ms) agli eventi giu' / sposta / su.
// Non dipende dall'hardware, cosi' si prova anche sul PC.
//
// Cosa sistema:
// - il primo campione di un tocco (pressione che sale) e' impreciso: si usa dal secondo;
// - gli ultimi campioni prima di staccare il dito scivolano verso il bordo: una linea di ritardo
//   di 3 campioni (45 ms) li butta via, cosi' un tocco non diventa uno scorrimento;
// - un campione cattivo isolato non stacca il tocco (servono 3 letture vuote di fila);
// - soglia di pressione con isteresi: serve un po' di forza per iniziare, poca per restare premuti.
#pragma once
#include <stdint.h>

enum { TE_UP = 0, TE_DOWN = 1, TE_MOVE = 2 };

struct TouchEv {
  uint8_t type;      // TE_UP, TE_DOWN, TE_MOVE
  int16_t x, y;      // grezzi 0..4095
  int16_t z;         // pressione (solo diagnostica)
  uint32_t t;        // ms
};

struct TouchSample {
  int z;             // pressione: z1 + 4095 - z2 (0 = nessun tocco)
  int x, y;          // mediana delle letture
  int spread;        // dispersione delle letture (alta = campione mosso o in transizione)
  uint32_t t;
};

class TouchFilter {
 public:
  int zPress = 250;      // pressione per iniziare un tocco (come la 1.2.1, provata sulla scheda)
  int zHold = 150;       // pressione per restare premuti
  int maxSpread = 120;   // dispersione massima (scarto interquartile) di un campione buono
  bool pressed = false;

  // elabora un campione; scrive al massimo 2 eventi in out e ne restituisce il numero
  int feed(const TouchSample& s, TouchEv* out) {
    int n = 0;
    bool inRange = s.x > 80 && s.x < 4015 && s.y > 80 && s.y < 4015;
    bool zOk = inRange && s.z > (pressed ? zHold : zPress);
    if (!zOk) {
      okN = 0;
      if (pressed && ++badN >= 3) {
        pressed = false;
        qn = 0;   // i campioni in ritardo sono quelli del distacco: via
        out[n++] = mk(TE_UP, lastX, lastY, 0, s.t);
      }
      return n;
    }
    badN = 0;
    if (s.spread > maxSpread) {   // dito presente ma lettura mossa: non conta ne' per iniziare ne' come posizione
      if (!pressed) okN = 0;
      return n;
    }
    if (!pressed) {
      if (++okN < 2) return n;
      fx = s.x; fy = s.y;
      pressed = true;
      qn = 0;
      lastX = fx; lastY = fy;
      out[n++] = mk(TE_DOWN, fx, fy, s.z, s.t);
      return n;
    }
    fx = (fx + s.x) / 2;
    fy = (fy + s.y) / 2;
    if (qn == DELAY) {
      lastX = qx[0]; lastY = qy[0];
      out[n++] = mk(TE_MOVE, qx[0], qy[0], qz[0], qt[0]);
      for (int i = 1; i < DELAY; i++) { qx[i - 1] = qx[i]; qy[i - 1] = qy[i]; qz[i - 1] = qz[i]; qt[i - 1] = qt[i]; }
      qn--;
    }
    qx[qn] = fx; qy[qn] = fy; qz[qn] = s.z; qt[qn] = s.t;
    qn++;
    return n;
  }

 private:
  static const int DELAY = 3;
  int okN = 0, badN = 0;
  int fx = 0, fy = 0, lastX = 0, lastY = 0;
  int qx[DELAY], qy[DELAY], qz[DELAY];
  uint32_t qt[DELAY];
  int qn = 0;
  static TouchEv mk(uint8_t type, int x, int y, int z, uint32_t t) {
    TouchEv e;
    e.type = type; e.x = (int16_t)x; e.y = (int16_t)y; e.z = (int16_t)z; e.t = t;
    return e;
  }
};
