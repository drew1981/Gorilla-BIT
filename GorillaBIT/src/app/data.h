// Dati mostrati da BIT: li riempie la rete, li disegnano le pagine.
#pragma once
#include <stdint.h>
#include <string.h>

enum Sky : uint8_t { W_SUN = 0, W_CLOUDS, W_RAIN, W_STORM, W_SNOW, W_FOG, W_NIGHT };
enum Icon : uint8_t { I_SUN = 0, I_MOON, I_PARTLY, I_CLOUD, I_RAIN, I_STORM, I_SNOW, I_FOG };

struct Weather {
  bool ok = false;
  Sky sky = W_SUN;
  bool veiled = false;                 // nuvole senza sole dietro (coperto, o di notte)
  char desc[24] = "";
  int8_t now = 0, lo = 0, hi = 0;
  uint8_t rain = 0, wind = 0;
  uint8_t src = 0;                     // 0 Open-Meteo, 1 OpenWeather
  uint8_t hh[6] = {};                  // ora di ogni colonna
  int8_t ht[6] = {};
  Icon hi_[6] = {};
  struct Day { int8_t lo, hi; Icon ic; uint8_t wd; } day[3] = {};   // wd: 0 = domenica
};

// Follower di un profilo, con gli ultimi 7 giorni. Il conteggio parte dalla prima lettura.
struct Followers {
  bool ok = false;
  int32_t n = 0;
  int16_t week[7] = {};                // variazione per giorno, l'ultimo e' oggi
  uint32_t day = 0;                    // giorno di week[6] (giorni dal 1970, ora locale)

  // nuova lettura; restituisce la variazione rispetto a prima (0 alla prima)
  int update(int32_t count, uint32_t today) {
    int d = ok ? (int)(count - n) : 0;
    roll(today);
    week[6] = (int16_t)(week[6] + d);
    n = count;
    ok = true;
    return d;
  }
  // e' cambiato giorno: la settimana scorre
  bool roll(uint32_t today) {
    if (!today) return false;
    if (!day) { day = today; return true; }
    if (today <= day) return false;
    uint32_t k = today - day;
    for (int i = 0; i < 7; i++) week[i] = i + k < 7 ? week[i + k] : 0;
    day = today;
    return true;
  }
  int sum() const { int s = 0; for (int v : week) s += v; return s; }
};

struct LocalTime { bool ok = false; uint8_t h = 0, m = 0, s = 0, wd = 0; uint32_t day = 0; };

enum NetState : uint8_t { N_NOWIFI = 0, N_CONNECTING, N_ONLINE, N_LOST };
enum LinkState : uint8_t { L_NONE = 0, L_WAIT, L_OK, L_EXPIRED, L_ERROR };   // accesso a un profilo

// schermata di configurazione
struct Setup {
  bool on = false, ap = false;
  char ssid[33] = "", pass[12] = "", url[48] = "", code[8] = "";
};

struct Status {
  NetState net = N_NOWIFI;
  LinkState link[2] = {L_NONE, L_NONE};
  LinkState owm = L_NONE;              // chiave OpenWeather (facoltativa)
  char city[24] = "Roma";
};
