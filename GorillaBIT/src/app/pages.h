#pragma once
#include "../core/canvas.h"
#include "data.h"
#include "face.h"

// cifre che girano quando il numero cambia
struct Roll { float t = 9; int d = 1; };

void drawClock(Canvas& c, const LocalTime& lt, bool colon, Col col);
void drawWeather(Canvas& c, float t, int sub, const Weather& w, const Status& st, const LocalTime& lt, bool colon);
// party: 0 niente, 1 festa, -1 follower perso
void drawFollowers(Canvas& c, float t, int sub, const Followers f[2], const Roll r[2], const Status& st, int party, const LocalTime& lt, bool colon);
void drawSetup(Canvas& c, float t, const Setup& s, bool wantSetup);
void drawSplash(Canvas& c, float t, bool other);
void drawOff(Canvas& c, bool battery);
void fmtDots(int32_t n, char* out);                      // 1248 -> 1.248
int32_t milestone(int32_t n, int32_t& from);             // prossimo traguardo e quello di partenza
