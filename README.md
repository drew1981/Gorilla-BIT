# Gorilla BIT · collaboratore da scrivania

![Schermate di Gorilla BIT: logo, saluto, espressione, meteo, prossime ore, follower](immagini/schermate.png)

Una faccina luminosa che vive sulla scrivania: 15 espressioni che cambiano colore con l'umore, il meteo, i follower di wired.velvet e gorillalab. Gira sulla stessa scheda di Ambient ASCII (**Freenove ESP32 Display FNK0114B**), in orizzontale, e può starci insieme.

Per provarla senza scheda apri `simulatore/index.html` nel browser. I numeri delle schermate sono di esempio.

## Tasti e tocco

| Gesto | Cosa fa |
|---|---|
| BOOT una volta | faccina: espressione successiva · meteo: adesso, ore, giorni · follower: insieme, wired.velvet, gorillalab |
| BOOT due volte | pagina successiva: faccina → meteo → follower |
| BOOT per 3 secondi | spegne |
| RESET | riaccende |
| RESET, poi BOOT mentre vedi il logo | passa all'altro firmware, se è caricato |
| Tocco sullo schermo | si sorprende; 4 di fila si arrabbia, 7 è stordito |
| Carezza | si innamora; se continua diventa timido |
| Dito fermo 2 secondi | impostazioni |

Non premere RESET con BOOT già premuto: il chip entra in modalità programmazione e lo schermo resta nero. Basta ripremere solo RESET.

## Cosa fa da solo

- Sbatte gli occhi, si guarda intorno e ogni tanto cambia umore. Dal lunedì al venerdì, dalle 9 alle 18, si concentra più spesso e ogni 50 minuti propone una pausa.
- Dopo 10 minuti da solo fa un pisolino di 5. Dalle 23 alle 7 dorme con lo schermo basso.
- Al primo contatto del mattino dà il buongiorno, con la faccia normale e il meteo, e racconta i follower arrivati di notte.
- A ogni nuovo follower fa festa e accende il LED sul retro.
- Con la batteria bassa chiede la USB; sotto 3,3 V per un minuto si spegne.

Orari e durate sono in `GorillaBIT/src/config.h`.

## Installazione (Arduino IDE)

1. Core **esp32 by Espressif Systems 3.x**, scheda **ESP32 Dev Module**, PSRAM **Disabled**.
2. Partition Scheme: **Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)**.
3. Apri `GorillaBIT/GorillaBIT.ino` e carica via USB. Non servono librerie esterne.
4. Alla prima accensione Gorilla BIT apre la sua rete Wi-Fi e mostra un codice QR: inquadralo e compila la pagina.

### Mettere anche Ambient ASCII

1. Nel progetto Ambient ASCII (repository a parte, versione 1.6 o successiva) apri `AmbientASCII.ino` con lo **stesso Partition Scheme**.
2. Sketch → **Esporta sketch compilato**: si crea `AmbientASCII.ino.bin` in una sottocartella di `build`. Non usare i file con bootloader, partitions o merged nel nome.
3. Su Gorilla BIT tieni il dito fermo sullo schermo, apri la pagina e carica quel file in "Secondo firmware".

Un caricamento via USB scrive sempre la prima metà della memoria e la rende predefinita: se carichi Ambient ASCII via USB, sostituisce Gorilla BIT.

## Meteo

Funziona subito, senza chiavi, con Open-Meteo. In alternativa puoi usare OpenWeather:

1. Entra in [OpenWeather](https://home.openweathermap.org/api_keys) e copia la chiave. Va bene il piano gratuito. Una chiave nuova si attiva entro un paio d'ore.
2. Su Gorilla BIT tieni il dito fermo sullo schermo, apri la pagina e incollala in "Chiave OpenWeather".

La fonte in uso è scritta in basso a sinistra nella pagina meteo. Se la chiave non è accettata, il meteo continua con Open-Meteo. Con OpenWeather gratuito le prossime ore vanno a passi di 3.

**Non scrivere mai chiavi o token nel codice: questo repository è pubblico.** Vanno solo nella pagina della scheda.

## Collegare i follower

Ogni profilo deve essere **Business o Creator** e ha bisogno di un suo token:

1. Su [Meta for Developers](https://developers.facebook.com) crea un'app di tipo Business.
2. Nel menu dell'app: Instagram → API setup with Instagram business login.
3. Premi **Generate token** accanto al profilo, accedi a Instagram e copia il token.
4. Incollalo nella pagina di Gorilla BIT.

Il token dura 60 giorni e BIT lo rinnova ogni settimana. Se resta spento più di 60 giorni serve un token nuovo. I token stanno nella memoria della scheda, che non è cifrata: non dare via la scheda senza averla cancellata (Arduino IDE → Erase All Flash).

## Dati

- Meteo: [Weather data by Open-Meteo.com](https://open-meteo.com), CC BY 4.0. L'accesso gratuito è **solo per uso non commerciale**.
- Con la chiave: [Weather data provided by OpenWeather](https://openweathermap.org/), licenza ODbL. L'uso commerciale è permesso, con l'attribuzione visibile.
- Follower: API ufficiale di Instagram, una lettura ogni 5 minuti. La settimana si riempie dal giorno del collegamento.
- Carattere: Fredoka, SIL Open Font License (`GorillaBIT/OFL-Fredoka.txt`). Codici QR: libreria di Project Nayuki, licenza MIT.

## Struttura e prove

```
GorillaBIT/src/core/    tela vettoriale a strisce, carattere, tasto, touch, codici QR
GorillaBIT/src/app/     espressioni, faccia, pagine, comportamento, lettura delle risposte
GorillaBIT/src/net/     Wi-Fi, ora, meteo, follower, pagina di configurazione
GorillaBIT/src/hal/     display, touch, LED, batteria, spegnimento, cambio firmware
simulatore/             simulazione da aprire nel browser
tools/                  prove e anteprima sul PC, generatore del carattere
```

```
sh tools/host/build.sh
tools/host/bit_test                 # prove del comportamento
tools/host/bit_preview /tmp/bit     # tutte le schermate in PPM
```

Il firmware non è ancora stato compilato con Arduino IDE né provato sulla scheda: per ora sono verificati il comportamento sul PC e la correttezza del codice rispetto agli header ufficiali del core ESP32 3.0.7.

© 2026 wired // velvet. Tutti i diritti riservati, salvo carattere e libreria QR.
