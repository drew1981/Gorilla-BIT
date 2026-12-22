// Rete di BIT: Wi-Fi, ora, meteo, follower, pagina di configurazione. Lavora in un task suo: lo schermo non si ferma mai.
#pragma once
#include "../app/app.h"

namespace net {
void load(App& app, bool& flip);     // impostazioni e storico dalla memoria
void begin();                        // avvia il task
void sync(App& app);                 // scambio dati con l'app, a ogni fotogramma
LocalTime localTime();
void saveFlip(bool flip);
void saveFollowers(const App& app);
void stop();                         // prima dello spegnimento
}  // namespace net
