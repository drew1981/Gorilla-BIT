// Gorilla BIT, collaboratore da scrivania - costanti
#pragma once
#include <stdint.h>

#define BIT_VERSION "1.1"
#define BIT_NAME    "Gorilla BIT"

// ---------- schermo: ST7789 in orizzontale ----------
#define SCR_W 320
#define SCR_H 240
#define STRIP_H 16

// ---------- profili Instagram mostrati (l'accesso si imposta dalla pagina di configurazione) ----------
#define PROFILE_0 "wired.velvet"
#define PROFILE_1 "gorillalab"

// ---------- abitudini ----------
#define NIGHT_FROM   23      // da quest'ora dorme, con lo schermo basso
#define NIGHT_TO      7
#define WORK_FROM     9      // orario di lavoro, dal lunedi' al venerdi'
#define WORK_TO      18
#define BREAK_MIN    50      // minuti di lavoro prima di proporre la pausa
#define ALONE_MIN    10      // minuti senza tocchi prima di addormentarsi
#define NAP_MIN       5      // durata del pisolino di giorno
#define NIGHT_WAKE_S 60      // di notte, dopo un tocco, resta sveglio per questi secondi
#define NIGHT_BRIGHT .08f

// ---------- dati ----------
#define WEATHER_MIN  15      // minuti tra due letture del meteo
#define FOLLOW_MIN    5      // minuti tra due letture dei follower
#define TOKEN_DAYS    7      // ogni quanti giorni si rinnova l'accesso a Instagram (scade dopo 60)
#define IG_API "https://graph.instagram.com/v26.0"
#define TZ_ROME "CET-1CEST,M3.5.0,M10.5.0/3"

// ---------- pin della scheda (Freenove FNK0114B / E32R28T) ----------
#define PIN_LCD_MOSI 13
#define PIN_LCD_MISO 12
#define PIN_LCD_SCK  14
#define PIN_LCD_CS   15
#define PIN_LCD_DC    2
#define PIN_LCD_BL   21
#define PIN_TP_CLK   25
#define PIN_TP_CS    33
#define PIN_TP_DIN   32
#define PIN_TP_DOUT  39
#define PIN_AUDIO_EN  4      // amplificatore: LOW = acceso (qui resta sempre spento)
#define PIN_BAT_ADC  34
#define PIN_BOOT      0
#define PIN_LED_R    22      // LED ad anodo comune: LOW = acceso
#define PIN_LED_G    16
#define PIN_LED_B    17
