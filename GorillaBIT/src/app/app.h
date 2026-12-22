// Il carattere di BIT: espressioni, sguardo, sonno, reazioni, pagine. Non dipende dall'hardware.
#pragma once
#include <stdint.h>
#include "../config.h"
#include "../core/boot_button.h"
#include "../core/canvas.h"
#include "data.h"
#include "face.h"
#include "pages.h"

class App {
 public:
  // ---- ingressi ----
  void begin(uint32_t now, uint32_t seed, bool otherFirmware);
  void bootEvent(int ev);                                   // BB_SINGLE, BB_DOUBLE, BB_OFF
  void bootState(bool pressed, bool busy, float hold);      // a ogni fotogramma
  void touchDown(float x, float y);
  void touchMove(float x, float y);
  void touchUp();
  void setTime(const LocalTime& lt) { time = lt; }
  void setBattery(float volts);
  void setWeather(const Weather& w) { weather = w; }
  void restoreFollowers(int i, const Followers& f) { fol[i] = f; }
  void setCount(int i, int32_t count);                      // nuova lettura dei follower
  void setupSaved();                                        // la pagina di configurazione ha salvato
  void setupClosed() { wantSetup = false; page = 0; }
  Status status;
  Setup setup;

  // ---- ciclo ----
  void step(uint32_t now);
  void draw(Canvas& c);

  // ---- uscite ----
  float bright = 1;                 // retroilluminazione 0..1
  Col led = BLACK;                  // LED sul retro
  uint8_t offWanted = 0;            // 1 dal tasto, 2 batteria scarica
  bool wantSetup = false;           // tenere aperta la configurazione
  bool flipWanted = false;          // capovolgere lo schermo
  bool switchWanted = false;        // passare all'altro firmware
  bool saveFollowers = false;       // storico cambiato: da salvare
  Followers fol[2];

  // ---- per le prove ----
  int page = 0, sub[3] = {0, 0, 0}, ex = X_NORMALE;
  enum Sleep { AWAKE = 0, NAP, NIGHT } asleep = AWAKE;
  const char* message() const { return before(msgT) ? msg : ""; }
  bool splash() const { return before(splashT); }
  void show(int id, float secs);
  void go(int p);

 private:
  uint32_t now = 0, t0 = 0, last = 0;
  float T = 0, dt = 0;              // tempo delle animazioni (riparte ogni ora) e passo
  LocalTime time;
  Weather weather;
  Roll roll[2];
  bool other = false, started = false;
  uint32_t splashT = 0, rng = 1;

  // espressione
  Pose p, v;
  Col lit = BLACK;
  float litf[3] = {0, 0, 0};
  int next = -1;
  bool man = false, blink = false, shut = false;
  uint32_t manT = 0, actT = 0, blinkT = 0, exT = 0;
  float cl = 1, lift = 0;
  // sguardo
  float g = 0, g2 = 0, tg = 0, tg2 = 0;
  uint32_t gazeT = 0;
  // pagine
  int to = 0, trd = 0, back = -1;
  float tr = 1;
  uint32_t backT = 0;
  // fumetto, festa, luce
  char msg[64] = "";
  uint32_t msgT = 0, partyT = 0, ledT = 0;
  int party = 0;
  Col ledCol = BLACK;
  float ledK = 0;
  // sonno, lavoro, saluti
  uint32_t aloneT = 0, napT = 0, workT = 0, lastUser = 0, greetDay = 0, battT = 0, setupT = 0;
  bool wasNight = false, battWarned = false;
  int nightD[2] = {0, 0};
  // tasto e tocco
  bool btn = false;
  float hold = 0;
  bool touching = false, longDone = false;
  float lx = 0, ly = 0, pet = 0;
  uint32_t touchT = 0, pokes[8] = {};
  int npoke = 0;
  uint32_t offT = 0;
  // cose da fare fra poco
  enum Job : uint8_t { J_NONE = 0, J_BLINK, J_GREET, J_NIGHT0, J_NIGHT1, J_NORMAL, J_SETUP };
  struct { uint32_t t; Job j; } jobs[8] = {};

  bool before(uint32_t t) const { return (int32_t)(now - t) < 0; }
  float rnd(float a, float b);
  void later(float secs, Job j);
  void run(Job j);
  void say(const char* s, float secs);
  void light(Col c, float secs) { ledCol = c; ledT = now + (uint32_t)(secs * 1000); }
  bool night() const { return time.ok && (time.h >= NIGHT_FROM || time.h < NIGHT_TO); }
  bool working() const { return time.ok && time.wd >= 1 && time.wd <= 5 && time.h >= WORK_FROM && time.h < WORK_TO; }
  int rest() const { return asleep ? X_DORME : X_NORMALE; }
  bool wake();                      // qualcuno c'e': vero se dormiva
  void greet(bool byUser);
  void react(int i, int d, bool overnight);
  void idle();
  void habits();
  void look(float x, float y);
  void single();
};
