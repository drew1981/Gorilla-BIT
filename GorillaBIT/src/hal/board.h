// Hardware della Freenove FNK0114B (ESP32-WROOM-32E, ST7789 240x320 in orizzontale, XPT2046)
#pragma once
#include <stdint.h>
#include "../config.h"
#include "../core/boot_button.h"
#include "../core/canvas.h"
#include "../core/touch_filter.h"

namespace board {
void powerOnPins();                              // da chiamare per prima cosa all'avvio
bool displayInit(bool flip);
void displayFlip(bool flip);                     // capovolge l'immagine
void displayAcquire();                           // aspetta che il buffer piu' vecchio sia libero
void displayPush(int y0, int h, uint16_t* buf);  // asincrono (DMA)
void displayWaitAll();
uint16_t* lineBuffer(int i);                     // due buffer DMA da SCR_W*STRIP_H
void backlight(float level);                     // 0..1

bool inputBegin();                               // avvia la lettura di touch e BOOT (task sul core 1)
bool touchPoll(TouchEv& e);                      // valori grezzi 0..4095
void touchToScreen(int rx, int ry, bool flip, float& x, float& y);
int bootPoll();                                  // prossimo evento del tasto BOOT (BB_NONE = nessuno)
bool bootPressed();
bool bootBusy();
float bootHold();                                // avanzamento della pressione lunga, 0..1

void led(Col c);
float batteryVolts();
bool otherFirmware();                            // c'e' un programma valido nell'altra meta' della memoria?
bool switchFirmware();                           // passa all'altro e riavvia; torna solo se non riesce
[[noreturn]] void powerOff();                    // spegne tutto e dorme: riparte solo con RESET
}  // namespace board
