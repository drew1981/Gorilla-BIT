// Tasto BOOT e batteria: dalle letture agli eventi. Non dipende dall'hardware, cosi' si prova anche sul PC.
//
// Tasto BOOT:
// - due pressioni ravvicinate = BB_DOUBLE (impostazioni);
// - tenuto premuto HOLD_MS    = BB_OFF (spegnimento), con l'avanzamento in progress();
// - una pressione sola        = BB_SINGLE (espressione o vista successiva).
// Se all'avvio il tasto e' gia' premuto si aspetta che venga lasciato: non puo' spegnere da solo.
#pragma once
#include <stdint.h>

enum { BB_NONE = 0, BB_SINGLE = 1, BB_DOUBLE = 2, BB_OFF = 3 };

class BootButton {
 public:
  static const uint32_t DEBOUNCE_MS = 30;    // i rimbalzi del contatto durano meno
  static const uint32_t DOUBLE_MS = 350;     // dalla fine della prima all'inizio della seconda
  static const uint32_t SHOW_MS = 700;       // da qui compare l'avviso di spegnimento
  static const uint32_t HOLD_MS = 3000;

  // da chiamare ogni 15 ms circa con la lettura del piedino
  int feed(bool down, uint32_t now) {
    if (!armed) {                            // prima lettura "libero" stabile
      if (down) { freeT = now; freeOk = true; return BB_NONE; }
      if (!freeOk) { freeT = now; freeOk = true; }
      if (now - freeT >= DEBOUNCE_MS) armed = true;
      return BB_NONE;
    }
    if (down != raw) { raw = down; rawT = now; }
    if (raw != stable && now - rawT >= DEBOUNCE_MS) {
      stable = raw;
      if (stable) {
        downT = rawT;
        second = pending && rawT - upT < DOUBLE_MS;
        if (second) pending = false;
      } else {
        upT = rawT;
        bool tap = upT - downT < SHOW_MS;    // oltre, era uno spegnimento annullato
        if (tap && second) { second = false; return BB_DOUBLE; }
        second = false;
        pending = tap && !fired;
        fired = false;
      }
    }
    if (stable && !fired && now - downT >= HOLD_MS) { fired = true; pending = false; return BB_OFF; }
    if (pending && !raw && now - upT >= DOUBLE_MS) { pending = false; return BB_SINGLE; }
    return BB_NONE;
  }

  // 0 = niente da mostrare, poi da 0 a 1 mentre si tiene premuto
  float progress(uint32_t now) const {
    if (!stable || fired) return 0;
    uint32_t h = now - downT;
    if (h <= SHOW_MS) return 0;
    return h >= HOLD_MS ? 1.f : (float)(h - SHOW_MS) / (float)(HOLD_MS - SHOW_MS);
  }

  bool pressed() const { return stable; }
  // premuto da poco o in attesa della seconda pressione: intanto BIT tiene gli occhi chiusi
  bool busy(uint32_t now) const { return pending || (stable && !fired && now - downT < SHOW_MS); }

 private:
  bool armed = false, freeOk = false;
  bool raw = false, stable = false, second = false, pending = false, fired = false;
  uint32_t freeT = 0, rawT = 0, downT = 0, upT = 0;
};

// Batteria scarica: sotto LOW_V per LOW_MS di fila. Sotto MIN_V la lettura non e' di una batteria collegata.
class LowBattery {
 public:
  static constexpr float LOW_V = 3.30f, MIN_V = 3.00f;
  static const uint32_t LOW_MS = 60000;
  bool feed(float volts, uint32_t now) {
    if (volts < MIN_V || volts >= LOW_V) { low = false; return false; }
    if (!low) { low = true; lowT = now; }
    return now - lowT >= LOW_MS;
  }

 private:
  bool low = false;
  uint32_t lowT = 0;
};
