/*
  GORILLA BIT · collaboratore da scrivania
  Una faccina con 15 espressioni, il meteo e i follower di wired.velvet e gorillalab,
  per Freenove ESP32 Display FNK0114B (2.8" 320x240 ST7789, touch resistivo).
  wired // velvet

  Arduino IDE: scheda "ESP32 Dev Module" (core esp32 di Espressif 3.x),
  Partition Scheme "Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)", PSRAM disabilitata.
  Nessuna libreria esterna.
*/
#include <Arduino.h>
#include "src/config.h"
#include "src/app/app.h"
#include "src/hal/board.h"
#include "src/net/net.h"

static App app;
static Canvas canvas;
static LowBattery lowBat;
static bool flip = false;
static float curBright = -1;

static void pushFrame() {
  int k = 0;
  for (int y = 0; y < SCR_H; y += STRIP_H, k++) {
    board::displayAcquire();
    uint16_t* buf = board::lineBuffer(k);
    canvas.lines(y, STRIP_H, buf);
    board::displayPush(y, STRIP_H, buf);
  }
}

// saluta e spegne: da qui si riparte solo con RESET
static void shutDown() {
  if (app.saveFollowers) net::saveFollowers(app);
  drawOff(canvas, app.offWanted == 2);
  pushFrame();
  board::backlight(1);
  net::stop();
  delay(app.offWanted == 2 ? 3500 : 1200);
  board::powerOff();
}

void setup() {
  board::powerOnPins();
  Serial.begin(115200);
  board::led(Col{0, 0, 0});
  net::load(app, flip);
  if (!board::displayInit(flip)) Serial.println("display: errore di inizializzazione");
  if (!board::inputBegin()) Serial.println("tasti: errore di avvio");
  app.begin(millis(), esp_random(), board::otherFirmware());
  net::begin();
  Serial.printf("Gorilla BIT %s, memoria libera %u\n", BIT_VERSION, (unsigned)ESP.getFreeHeap());
}

void loop() {
  static uint32_t lastBat = 0, fpsT = 0;
  static int fpsN = 0;
  const uint32_t now = millis();

  // ingressi
  TouchEv te;
  while (board::touchPoll(te)) {
    float x, y;
    board::touchToScreen(te.x, te.y, flip, x, y);
    if (te.type == TE_DOWN) app.touchDown(x, y);
    else if (te.type == TE_MOVE) app.touchMove(x, y);
    else app.touchUp();
  }
  int be;
  while ((be = board::bootPoll()) != BB_NONE) app.bootEvent(be);
  app.bootState(board::bootPressed(), board::bootBusy(), board::bootHold());
  app.setTime(net::localTime());
  if (now - lastBat > 5000) {
    lastBat = now;
    float v = board::batteryVolts();
    app.setBattery(v);
    if (lowBat.feed(v, now)) app.offWanted = 2;
  }
  net::sync(app);

  // un passo di vita e un fotogramma
  app.step(now);
  if (app.offWanted) shutDown();               // non ritorna
  if (app.switchWanted) { app.switchWanted = false; board::switchFirmware(); }
  if (app.flipWanted) { app.flipWanted = false; flip = !flip; board::displayFlip(flip); net::saveFlip(flip); }
  if (app.saveFollowers) { app.saveFollowers = false; net::saveFollowers(app); }
  app.draw(canvas);
  pushFrame();
  if (app.bright != curBright) { curBright = app.bright; board::backlight(curBright); }
  board::led(app.led);

  // diagnostica
  fpsN++;
  if (now - fpsT > 10000) {
    Serial.printf("fps %.1f  memoria libera %u  minima %u%s\n", fpsN * 1000.f / (now - fpsT), (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(), canvas.overflow ? "  TELA PIENA" : "");
    fpsN = 0; fpsT = now;
  }
  uint32_t used = millis() - now;              // al massimo 30 fotogrammi al secondo
  delay(used < 33 ? 33 - used : 1);
}
