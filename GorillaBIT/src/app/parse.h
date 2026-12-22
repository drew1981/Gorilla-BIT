// Lettura delle risposte di Open-Meteo e Instagram. Non dipende dall'hardware.
#pragma once
#include "data.h"

// cerca "chiave": dopo p e restituisce il punto del valore (nullptr se non c'e')
const char* jfind(const char* p, const char* key);
bool jnum(const char* p, const char* key, float& out);
int jarr(const char* p, const char* key, float* out, int cap);      // null diventa NAN
bool jstr(const char* p, const char* key, char* out, int cap);

// risposta di /v1/forecast (current, hourly da adesso, daily); wd = giorno della settimana di oggi
bool parseWeather(const char* json, int wd, Weather& w);
// risposta della ricerca per nome
bool parsePlace(const char* json, float& lat, float& lon);
// OpenWeather: tempo attuale, poi previsioni ogni 3 ore. La risposta delle previsioni e' lunga (16 KB):
// si legge un pezzo alla volta, un oggetto dell'elenco per volta.
bool parseOwNow(const char* json, Weather& w, int32_t& utcOffset, uint32_t& now);
class OwForecast {
 public:
  void feed(const char* p, int n);
  // completa w (gia' riempito da parseOwNow) con ore e giorni
  bool finish(Weather& w, int32_t utcOffset, uint32_t now) const;
 private:
  struct Item { uint32_t dt; int8_t t, lo, hi; uint8_t k, pop; bool night; };
  Item it[40];
  int ni = 0, n = 0, depth = 0;
  bool str = false, esc = false, big = false;
  char ob[900];
  void item();
};
// 0 = letto, 1 = accesso scaduto o revocato, 2 = altro errore
int parseFollowers(const char* json, int http, int32_t& count, char* user, int cap);

uint32_t civilDay(int y, int m, int d);                              // giorni dal 1970
