// Implementazione per ESP32 (core Arduino 3.x / ESP-IDF 5). Stessa base di Ambient ASCII.
#if defined(ESP_PLATFORM)
#include <Arduino.h>
#include "board.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "esp_ota_ops.h"
#include "esp_sleep.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"

#if !defined(ESP_ARDUINO_VERSION_MAJOR) || ESP_ARDUINO_VERSION_MAJOR < 3
#error "Serve il core Arduino ESP32 versione 3.x (Strumenti > Scheda > Gestore schede > esp32 by Espressif)"
#endif

namespace board {

// ---------------- display ----------------
static esp_lcd_panel_io_handle_t s_io = nullptr;
static esp_lcd_panel_handle_t s_panel = nullptr;
static SemaphoreHandle_t s_done = nullptr;   // conta i trasferimenti DMA completati
static volatile int s_inflight = 0;
static uint16_t* s_buf[2] = {nullptr, nullptr};

static bool IRAM_ATTR onTransDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*) {
  BaseType_t hp = pdFALSE;
  xSemaphoreGiveFromISR(s_done, &hp);
  return hp == pdTRUE;
}

bool displayInit(bool flip) {
  s_done = xSemaphoreCreateCounting(8, 0);
  spi_bus_config_t bus;
  memset(&bus, 0, sizeof(bus));
  bus.mosi_io_num = PIN_LCD_MOSI;
  bus.miso_io_num = PIN_LCD_MISO;
  bus.sclk_io_num = PIN_LCD_SCK;
  bus.quadwp_io_num = -1;
  bus.quadhd_io_num = -1;
  bus.max_transfer_sz = SCR_W * STRIP_H * 2 + 16;
  if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return false;

  esp_lcd_panel_io_spi_config_t io;
  memset(&io, 0, sizeof(io));
  io.cs_gpio_num = PIN_LCD_CS;
  io.dc_gpio_num = PIN_LCD_DC;
  io.spi_mode = 0;
  io.pclk_hz = 80 * 1000 * 1000;   // pin nativi HSPI: 80 MHz come nel setup Freenove
  io.trans_queue_depth = 4;
  io.on_color_trans_done = onTransDone;
  io.lcd_cmd_bits = 8;
  io.lcd_param_bits = 8;
  if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io, &s_io) != ESP_OK) return false;

  esp_lcd_panel_dev_config_t pc;
  memset(&pc, 0, sizeof(pc));
  pc.reset_gpio_num = -1;
  pc.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR;
  pc.bits_per_pixel = 16;
  if (esp_lcd_new_panel_st7789(s_io, &pc, &s_panel) != ESP_OK) return false;
  esp_lcd_panel_reset(s_panel);
  esp_lcd_panel_init(s_panel);
  // stessi parametri di alimentazione e gamma del driver usato da Freenove per questo pannello
  static const uint8_t PORCH[] = {0x0c, 0x0c, 0x00, 0x33, 0x33};
  static const uint8_t PVG[] = {0xd0, 0x00, 0x02, 0x07, 0x0a, 0x28, 0x32, 0x44, 0x42, 0x06, 0x0e, 0x12, 0x14, 0x17};
  static const uint8_t NVG[] = {0xd0, 0x00, 0x02, 0x07, 0x0a, 0x28, 0x31, 0x54, 0x47, 0x0e, 0x1c, 0x17, 0x1b, 0x1e};
  static const uint8_t P1[] = {0x35}, P2[] = {0x28}, P3[] = {0x0c}, P4[] = {0x01, 0xff}, P5[] = {0x10}, P6[] = {0x20}, P7[] = {0x0f}, P8[] = {0xa4, 0xa1};
  esp_lcd_panel_io_tx_param(s_io, 0xB2, PORCH, sizeof(PORCH));
  esp_lcd_panel_io_tx_param(s_io, 0xB7, P1, 1);
  esp_lcd_panel_io_tx_param(s_io, 0xBB, P2, 1);
  esp_lcd_panel_io_tx_param(s_io, 0xC0, P3, 1);
  esp_lcd_panel_io_tx_param(s_io, 0xC2, P4, 2);
  esp_lcd_panel_io_tx_param(s_io, 0xC3, P5, 1);
  esp_lcd_panel_io_tx_param(s_io, 0xC4, P6, 1);
  esp_lcd_panel_io_tx_param(s_io, 0xC6, P7, 1);
  esp_lcd_panel_io_tx_param(s_io, 0xD0, P8, 2);
  esp_lcd_panel_io_tx_param(s_io, 0xE0, PVG, sizeof(PVG));
  esp_lcd_panel_io_tx_param(s_io, 0xE1, NVG, sizeof(NVG));
  esp_lcd_panel_invert_color(s_panel, false);
  esp_lcd_panel_swap_xy(s_panel, true);           // orizzontale, con la USB a destra
  esp_lcd_panel_mirror(s_panel, !flip, flip);
  esp_lcd_panel_disp_on_off(s_panel, true);

  for (int i = 0; i < 2; i++) s_buf[i] = (uint16_t*)heap_caps_malloc(SCR_W * STRIP_H * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  ledcAttach(PIN_LCD_BL, 5000, 8);
  backlight(0);                                   // si accende con la prima immagine
  return s_buf[0] && s_buf[1];
}

void displayFlip(bool flip) {
  if (!s_panel) return;
  displayWaitAll();
  esp_lcd_panel_mirror(s_panel, !flip, flip);
}

uint16_t* lineBuffer(int i) { return s_buf[i & 1]; }

void displayAcquire() {
  // con due buffer: prima di riempirne uno, il trasferimento di due giri fa deve essere finito
  while (s_inflight >= 2) {
    xSemaphoreTake(s_done, portMAX_DELAY);
    s_inflight--;
  }
}

void displayPush(int y0, int h, uint16_t* buf) {
  displayAcquire();
  s_inflight++;
  esp_lcd_panel_draw_bitmap(s_panel, 0, y0, SCR_W, y0 + h, buf);
}

void displayWaitAll() {
  while (s_inflight > 0) {
    xSemaphoreTake(s_done, portMAX_DELAY);
    s_inflight--;
  }
}

void backlight(float level) {
  int d = (int)(level * 255);
  ledcWrite(PIN_LCD_BL, d < 0 ? 0 : d > 255 ? 255 : d);
}

// ---------------- touch XPT2046 (SPI software sui pin dedicati) ----------------
// Lettura identica ad Ambient ASCII (clock lento, il pannello ha bisogno di tempo per assestarsi),
// fatta da un task ogni 15 ms: gli eventi vanno in coda e nessun tocco breve si perde.
static QueueHandle_t s_tq = nullptr;
static TouchFilter s_tf;

static uint16_t tpXfer(uint8_t cmd) {
  for (int i = 7; i >= 0; i--) {
    digitalWrite(PIN_TP_DIN, (cmd >> i) & 1);
    delayMicroseconds(1);
    digitalWrite(PIN_TP_CLK, HIGH);
    delayMicroseconds(1);
    digitalWrite(PIN_TP_CLK, LOW);
  }
  uint16_t v = 0;
  for (int i = 0; i < 16; i++) {
    digitalWrite(PIN_TP_CLK, HIGH);
    delayMicroseconds(1);
    v = (v << 1) | (digitalRead(PIN_TP_DOUT) ? 1 : 0);
    digitalWrite(PIN_TP_CLK, LOW);
    delayMicroseconds(1);
  }
  return (v >> 3) & 0x0FFF;   // 1 bit di attesa, 12 bit di dato, 3 zeri
}
static void sort4(uint16_t* a) {
  for (int i = 0; i < 4; i++)
    for (int j = i + 1; j < 4; j++)
      if (a[j] < a[i]) { uint16_t t = a[i]; a[i] = a[j]; a[j] = t; }
}
// legge un asse 6 volte di fila e tiene le ultime 4: le prime servono al pannello (e ai suoi
// condensatori di filtro) per assestarsi. Alternando X e Y a ogni lettura, come nella 1.2.1,
// ogni misura partiva "sporca" del valore dell'altro asse e le posizioni si schiacciavano
// verso il centro: punti diversi sembravano lo stesso punto.
static void tpAxis(uint8_t cmd, uint16_t* out4) {
  tpXfer(cmd);
  tpXfer(cmd);
  for (int i = 0; i < 4; i++) out4[i] = tpXfer(cmd);
  sort4(out4);
}
static void tpSample(TouchSample& s) {
  digitalWrite(PIN_TP_CS, LOW);
  uint16_t z1 = tpXfer(0xB1), z2 = tpXfer(0xC1);
  uint16_t xs[4], ys[4];
  tpAxis(0xD1, xs);
  tpAxis(0x91, ys);
  tpXfer(0xD0);   // spegne l'ADC
  digitalWrite(PIN_TP_CS, HIGH);
  s.x = (xs[1] + xs[2]) / 2;
  s.y = (ys[1] + ys[2]) / 2;
  int sx = xs[2] - xs[1], sy = ys[2] - ys[1];
  s.spread = sx > sy ? sx : sy;
  s.z = z1 > 20 ? (int)z1 + 4095 - (int)z2 : 0;
  s.t = millis();
}

// ---------------- tasto BOOT (letto insieme al touch, ogni 15 ms) ----------------
static BootButton s_boot;
static QueueHandle_t s_bq = nullptr;
static volatile float s_bootHold = 0;
static volatile bool s_bootDown = false, s_bootBusy = false, s_inputStop = false, s_inputStopped = false;

static void bootSample() {
  uint32_t t = millis();
  int ev = s_boot.feed(digitalRead(PIN_BOOT) == LOW, t);
  s_bootHold = s_boot.progress(t);
  s_bootDown = s_boot.pressed();
  s_bootBusy = s_boot.busy(t);
  if (ev != BB_NONE) xQueueSend(s_bq, &ev, 0);
}
int bootPoll() {
  int ev = BB_NONE;
  if (s_bq) xQueueReceive(s_bq, &ev, 0);
  return ev;
}
bool bootPressed() { return s_bootDown; }
bool bootBusy() { return s_bootBusy; }
float bootHold() { return s_bootHold; }

static void inputTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    if (s_inputStop) { s_inputStopped = true; vTaskSuspend(nullptr); }
    bootSample();
    TouchSample s;
    tpSample(s);
    TouchEv ev[2];
    int n = s_tf.feed(s, ev);
    // gli spostamenti si possono perdere se la coda e' piena, inizio e fine del tocco no
    for (int i = 0; i < n; i++) xQueueSend(s_tq, &ev[i], ev[i].type == TE_MOVE ? 0 : pdMS_TO_TICKS(30));
    vTaskDelayUntil(&last, pdMS_TO_TICKS(15));
  }
}
bool inputBegin() {
  if (s_tq) return true;
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_TP_CLK, OUTPUT);
  pinMode(PIN_TP_CS, OUTPUT);
  pinMode(PIN_TP_DIN, OUTPUT);
  pinMode(PIN_TP_DOUT, INPUT);
  digitalWrite(PIN_TP_CS, HIGH);
  digitalWrite(PIN_TP_CLK, LOW);
  s_tq = xQueueCreate(64, sizeof(TouchEv));
  s_bq = xQueueCreate(8, sizeof(int));
  if (!s_tq || !s_bq) return false;
  return xTaskCreatePinnedToCore(inputTask, "input", 4096, nullptr, 2, nullptr, 1) == pdPASS;
}
bool touchPoll(TouchEv& e) { return s_tq && xQueueReceive(s_tq, &e, 0) == pdTRUE; }
void touchToScreen(int rx, int ry, bool flip, float& x, float& y) {
  // calibrazione Freenove del pannello in verticale, poi girata in orizzontale
  float px = 254.2f - .064725f * rx, py = -15.3f + .08595f * ry;
  x = py; y = 239 - px;
  if (flip) { x = 319 - x; y = 239 - y; }
}

// ---------------- LED sul retro, batteria ----------------
void led(Col c) {
  static bool on = false;
  if (!on) { ledcAttach(PIN_LED_R, 5000, 8); ledcAttach(PIN_LED_G, 5000, 8); ledcAttach(PIN_LED_B, 5000, 8); on = true; }
  ledcWrite(PIN_LED_R, 255 - c.r); ledcWrite(PIN_LED_G, 255 - c.g); ledcWrite(PIN_LED_B, 255 - c.b);   // anodo comune
}
float batteryVolts() { return analogReadMilliVolts(PIN_BAT_ADC) * 2.0f / 1000.0f; }

// ---------------- i due firmware ----------------
static const esp_partition_t* otherSlot() {
  const esp_partition_t* p = esp_ota_get_next_update_partition(nullptr);
  esp_app_desc_t d;
  return p && p != esp_ota_get_running_partition() && esp_ota_get_partition_description(p, &d) == ESP_OK ? p : nullptr;
}
bool otherFirmware() { return otherSlot() != nullptr; }
bool switchFirmware() {
  const esp_partition_t* p = otherSlot();
  if (!p || esp_ota_set_boot_partition(p) != ESP_OK) return false;
  backlight(0);
  esp_restart();
  return true;
}

// ---------------- spegnimento ----------------
// Deep sleep senza sorgenti di risveglio: il chip si ferma e riparte solo con RESET (o togliendo e ridando corrente).
// I piedini che accendono qualcosa vengono bloccati nello stato "spento".
static void holdPin(int pin, int level) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, level);
  gpio_hold_en((gpio_num_t)pin);
}
void powerOff() {
  s_inputStop = true;
  for (int i = 0; i < 50 && !(s_inputStopped || !s_tq); i++) delay(10);
  led(Col{0, 0, 0});
  backlight(0);
  if (s_panel) {
    displayWaitAll();
    esp_lcd_panel_disp_on_off(s_panel, false);
    esp_lcd_panel_io_tx_param(s_io, 0x10, nullptr, 0);   // pannello in sospensione
    delay(120);
  }
  ledcDetach(PIN_LCD_BL);
  ledcDetach(PIN_LED_R); ledcDetach(PIN_LED_G); ledcDetach(PIN_LED_B);
  pinMode(PIN_LED_R, INPUT); pinMode(PIN_LED_G, INPUT); pinMode(PIN_LED_B, INPUT);
  holdPin(PIN_LCD_BL, LOW);
  holdPin(PIN_AUDIO_EN, HIGH);
  holdPin(PIN_TP_CS, HIGH);
  gpio_deep_sleep_hold_en();
  Serial.println("spento: RESET per riaccendere");
  Serial.flush();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  esp_deep_sleep_start();
  for (;;) {}
}
// all'avvio: libera i piedini bloccati dallo spegnimento (RESET lo fa gia', questo e' per sicurezza)
void powerOnPins() {
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)PIN_LCD_BL);
  gpio_hold_dis((gpio_num_t)PIN_AUDIO_EN);
  gpio_hold_dis((gpio_num_t)PIN_TP_CS);
  pinMode(PIN_AUDIO_EN, OUTPUT);
  digitalWrite(PIN_AUDIO_EN, HIGH);      // BIT non parla: amplificatore spento
}

}  // namespace board
#endif
