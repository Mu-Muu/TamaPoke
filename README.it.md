<div align="center">

<img src="docs/banner.png" alt="TamaPoke sullo schermo rotondo: orologio in standby, scheda del Pokémon, il prato (schermata principale), copertina di una regione del Pokédex e negozio" width="100%">

# TamaPoke with Chess

Un dolce Pokémon da accudire che vive di vere partite su **chess.com**.<br>
Gioca a scacchi, guadagna punti e spendili in dolcetti, uova e pozioni per un compagno che cresce giorno dopo giorno<br>
in un piccolo prato in pixel, con gli amici del suo ranch, uova che si schiudono con calma e un posto nuovo da visitare ogni mattina.

[![chess.com](https://img.shields.io/badge/chess.com-games%20%E2%86%92%20points-81B64C?logo=chessdotcom&logoColor=white)](#perché-questo-progetto)
[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://mu-muu.github.io/TamaPoke/web/?lang=it)
[![Pokémon](https://img.shields.io/badge/Pok%C3%A9mon-1025-FFCB05)](#in-numeri)
[![Fotogrammi di animazione](https://img.shields.io/badge/animation%20frames-97%2C162-8E6BD8)](#in-numeri)
[![Board](https://img.shields.io/badge/board-ESP32--S3%20AMOLED%201.75-E7352C?logo=espressif&logoColor=white)](#hardware)
[![UI](https://img.shields.io/badge/UI-11%20languages-4C9BE8)](README.zh-CN.md)

**[Punti chess.com](#perché-questo-progetto)** · **[In numeri](#in-numeri)** · **[Differenze](#differenze-dalloriginale)** · **[Hardware](#hardware)** · **[Custodia](#custodia-stampata-in-3d)** · **[Compilare e installare](#compilazione-e-flash)** · **[Come si gioca](#come-si-gioca)**

[English](README.md) · [简体中文](README.zh-CN.md) · [Español](README.es.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · **Italiano** · [Português](README.pt.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Nederlands](README.nl.md)

<a href="https://mu-muu.github.io/TamaPoke/?lang=it#build"><img src="docs/demo.gif" alt="La vera scheda nella sua custodia su una scrivania: una sera di Natale innevata in giardino, e il Pokémon riceve uno spuntino" width="360"></a>

</div>

**[Sito web](https://mu-muu.github.io/TamaPoke/?lang=it)**: schiudi un uovo, prova un problema di scacchi e fai una gara nel browser, e guarda un [video della vera scheda](https://mu-muu.github.io/TamaPoke/?lang=it#build). Nuovo del gioco? Leggi la **[guida del giocatore](https://mu-muu.github.io/TamaPoke/guide/?lang=it)**.

**[Installalo dal browser](https://mu-muu.github.io/TamaPoke/web/?lang=it)** (Chrome o Edge su un computer, senza bisogno di Arduino).

Un Pokémon virtuale da accudire per la **Waveshare ESP32-S3-Touch-AMOLED-1.75** (AMOLED
rotondo 466×466 con touch). È nato da
[socquique/TamaPoke](https://github.com/socquique/TamaPoke) v1.18 e da allora
è cresciuto per conto suo, come una simulazione di vita più lenta e dolce: tutte le **1025** specie, un'interfaccia in **undici
lingue**, niente lotte e un Pokémon che cresce giorno dopo giorno in un prato tutto
suo, dove gli amici del ranch vengono a giocare, le uova si schiudono e partono i viaggi.

> [!IMPORTANT]
> **Solo per uso personale.** Puoi costruirlo e giocarci tu. Non è consentito
> venderlo, vendere schede o kit che lo usano, farsi pagare per installarlo o condividere
> versioni modificate. Il codice è CC BY-NC-ND 4.0; gli sprite provengono
> da PMD SpriteCollab (CC BY-NC 4.0). Pokémon è © Nintendo / Creatures /
> GAME FREAK / The Pokémon Company; questo progetto non è affiliato né
> approvato da loro. Vedi [Riconoscimenti](#riconoscimenti) e [Licenza](#licenza).

## In numeri

| | |
|---|---|
| **1.025** | Pokémon nel Pokédex, di nove regioni. 983 sono animati e si possono allevare. |
| **97.162** | fotogrammi di animazione in 16.098 animazioni: camminare, dormire, mangiare, saltellare… Tutti disegnati dagli artisti di [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab). |
| **973 + 41** | forme cromatiche e forme Mega |
| **201** | luoghi in cui viaggiare, su mappe originali in pixel art. Crepuscolo, notte, pioggia e inverno danno loro 1.275 aspetti diversi. |
| **72** | palestre, più i Superquattro e un Campione in ciascuna delle nove regioni |
| **11** | prove sportive, 13 feste e 15 medaglie |
| **11** | lingue, con 696 testi a schermo in ciascuna |
| **1.324** | test automatici che controllano le regole del gioco |

Contati tramite script dai file della versione 2026.12.29. Gli altri 42 Pokémon non hanno
ancora sprite animati: hanno solo un numero e un nome nel Pokédex.

## Perché questo progetto

L'ho fatto per mia figlia. Adora gli scacchi, ma come ogni bambina a volte
perde la voglia di allenarsi. Così questo Pokémon vive di scacchi: le partite che gioca su
chess.com diventano punti, e con i punti compra dolcetti, pozioni, uova e
accessori per il suo compagno.

**Gioca su chess.com → la scheda si aggiorna ogni notte → con i punti compri dolcetti, uova e
pozioni → la mattina dopo il Pokémon festeggia le partite del giorno prima.**

- Contano solo le partite vere: con almeno 10 minuti di tempo base, o partite giornaliere.
  Blitz, bullet e partite contro i bot no. Una vittoria vale 10 punti, una patta 7
  e una sconfitta 5 (una partita persa insegna quanto una vinta), e i nuovi record
  personali (rating, tattica, Puzzle Rush) danno bonus, così l'allenamento ripaga.
- Tutto il resto dà solo pochi punti (passi, un piccolo raccolto al
  ranch), così gli scacchi restano il modo principale per guadagnare.
- Le cure di base (cibo, gioco, bagno, sonno) sono sempre gratis. Saltare gli scacchi non
  fa mai male al Pokémon; giocare rende solo la sua vita più ricca.
- La scheda si aggiorna una volta a notte, e il giorno dopo il Pokémon festeggia
  le partite del giorno prima ("Hai vinto 3 partite!").
- Legge solo i dati pubblici di chess.com di un nome utente (la
  [Published-Data API](https://www.chess.com/news/view/published-data-api)):
  niente login, niente password, e non pubblica mai nulla su chess.com.
- Il nome utente si inserisce nella pagina di configurazione Wi-Fi della scheda (vedi [Wi-Fi](#wi-fi)),
  così anche la versione dell'installer web guadagna punti scacchi. Se compili il firmware
  da solo puoi anche impostare un valore predefinito in `config_private.h` (vedi
  [Impostazioni personali](#opzioni-personali)).

## Differenze dall'originale

| | Originale v1.18 | TamaPoke with Chess |
|---|---|---|
| Specie | Gen 1 (151) | Gen 1-9 (1025), una pagina del Pokédex per regione |
| Lingue | 8 | 11: inglese, cinese semplificato, spagnolo, francese, tedesco, italiano, portoghese, giapponese, coreano, con i nomi ufficiali di Pokémon, capipalestra e medaglie in ciascuna, più russo e olandese (con i nomi inglesi) |
| Crescita | +1 livello all'ora, evoluzione per livello, statistiche di lotta, minigioco della palla | evoluzione per età con livelli coerenti, un giorno di Megaevoluzione, nature, malattie, abilità, niente lotte |
| Torneo | — | undici prove contro due Pokémon a caso (pista, piscina, salti, pesi, scalata, tuffi, pattini, fiaccola, campestre), decise da statistiche e tipo, senza combattere |
| Palestre | — | 8 palestre per regione (72), prove a squadre 3 contro 3 contro i capipalestra e i loro Pokémon dell'anime, medaglie, Superquattro e Campione |
| Giochi | — | frutteto, pesca, miniera e caccia al tesoro per tipo; costano punti scacchi e danno frutti per l'allenamento, uova e frammenti di Megapietra |
| Amici | — | avvicina due schede per diventare amici: giochi insieme, regali, scambi di Pokémon del ranch, foto, gare e palestre insieme; da lontano, visite, cartoline, regali, messaggi vocali (con una casella di posta privata) e inviti a restare un giorno intero, per un pigiama party o una giornata di lavoro (tutto cifrato) |
| Da solo | — | pianificatore di comportamento, fumetti, si prende cura di sé quando è in carica |
| Collezione | galleria Pokédex, serie, legame, medaglie | aggiunge ranch, album, pagina dei dati, accessori |
| Punti | — | partite su chess.com, passi (anche da un iPhone), allenamento di hockey, premi delle regioni → negozio e giochi |
| Schermata principale | sfondi per bioma e ora del giorno | un prato in pixel visto dall'alto (la vecchia vista ravvicinata è ancora nelle opzioni) |
| Vita nel prato | — | tre amici del ranch a casa con 29 scene insieme, uova a tempo, viaggi in 201 luoghi originali, un atlante con timbri e cartoline |
| Mondo | — | meteo reale, alba/tramonto, stagioni, feste, paesaggi delle regioni |
| Genitori | — | un timer di gioco: si gioca per un po', poi la scheda si blocca per una pausa; solo il codice genitore la fa finire prima |
| Extra | batteria, luminosità ridotta, installer web | aggiunge orologio in standby, ora NTP, backup su SD (giornaliero o su richiesta), controllo opzionale di Stack-chan |

## Hardware

- [ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  (Standard o -G; l'originale segnala che la versione "-B" ha una custodia che
  non va bene, e la "1.75C" è un'altra scheda).
- Una scheda microSD (FAT32) per gli sprite, le mappe di viaggio, il ranch, l'album e i backup.
- Opzionale: una batteria LiPo da 3.7 V con connettore MX1.25 (controlla la polarità) e un piccolo
  altoparlante sul connettore MX1.25 per l'altoparlante.
- Opzionale: la custodia a Poké Ball stampata in 3D dell'originale
  ([MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)),
  con 3 viti M2×4 mm e 4 magneti a disco (6×2 mm). Vedi
  [Custodia stampata in 3D](#custodia-stampata-in-3d).

### Custodia stampata in 3D

La custodia è la Poké Ball del progetto originale su
[MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi),
un remix di [“Pokeball” di yoyothechicken](https://makerworld.com/es/models/839922-pokeball).
La scheda sta nella metà superiore rossa, con lo schermo inclinato verso di te; la
batteria e l'altoparlante opzionali vanno nella metà inferiore bianca. I file e le
impostazioni di stampa sono sulla pagina di MakerWorld. I passaggi per il firmware lì sono per il
progetto originale: per questo, usa l'[installer web](#installer-web).

Oltre alle parti stampate (due metà, un anello cerniera, la copertura del tasto di accensione, il
pulsante e i 4 perni di allineamento), ti servono:

- 3 viti M2×4 mm e un piccolo cacciavite a croce
- 4 magneti a disco, 6×2 mm
- un po' di colla per il pulsante
- opzionale: una LiPo di circa 42 × 25.5 × 11 mm e un altoparlante di circa
  30.5 × 20.5 × 6.7 mm (le misure indicate sulla pagina MakerWorld); un cavo USB-C
  dritto la ricarica dalla fessura sul lato, senza aprire la sfera

Montaggio:

1. **Prima fai il flash e prepara la scheda SD**, finché la scheda è facile da raggiungere
   (vedi [Compilazione e flash](#compilazione-e-flash)).
2. **Scheda:** appoggiala nella metà superiore con lo schermo rivolto verso la
   finestra e fissala con le 3 viti M2×4 mm. Stringi solo finché la scheda
   non balla più. Posala con delicatezza: non piegare né tirare mai il cavo flat dello schermo,
   o il pannello può rompersi.
3. **Tasto di accensione** (solo nella versione con "tasto di accensione esterno"): metti la
   copertura stampata sopra il tasto PWR della scheda.
4. **Batteria e altoparlante** (opzionali): mettili nei loro alloggiamenti nella metà
   inferiore e collegali ai connettori BAT e SPK della scheda.
5. **Perni di allineamento:** inserisci i 4 perni nei fori del bordo, i due da 8 mm
   dietro e i due da 6 mm davanti.
6. **Magneti:** premi i 4 magneti nelle loro sedi. Controlla che le due
   metà si attraggano prima di incollare qualcosa.
7. **Cerniera:** aggancia ogni metà all'anello cerniera. L'anello stampato già montato è il
   più semplice; se non gira liberamente, stampa l'altro anello e infilaci un corto
   pezzo di filamento da 1.75 mm come perno. Ora la sfera si apre
   a conchiglia e i magneti la tengono chiusa.
8. **Pulsante:** inserisci il pulsante interno in quello esterno e incollalo su una delle
   due metà.

## Compilazione e flash

Il modo più semplice è l'[installer web](#installer-web): basta un browser.
Per compilare il firmware da solo, vedi [Compilare con Arduino](#compilare-con-arduino).

### Installer web

1. Su un computer, apri l'[installer web](https://mu-muu.github.io/TamaPoke/web/?lang=it)
   in **Chrome** o **Edge** (gli altri browser non comunicano con i dispositivi USB).
2. Collega la scheda con un cavo USB-C, premi **Installa TamaPoke** e scegli la
   porta della scheda. Ci vuole circa un minuto.
3. **Erase device:** spuntalo solo su una scheda nuova o che aveva un altro
   firmware. **Quando aggiorni, lascialo senza spunta:** così l'installer scrive solo
   il programma, e il tuo Pokémon, i punti, gli amici e il Wi-Fi restano. Se lo spunti
   cancelli tutta la scheda, Pokémon compreso.
4. Non compare nessuna porta? Prova un altro cavo (alcuni servono solo a caricare), o tieni premuto **BOOT**
   mentre la colleghi.
5. **Scheda SD:** premi **Scarica i file per la SD** nella stessa pagina (o scarica
   `tamapoke-sd.zip` dall'
   [ultima release](https://github.com/Mu-Muu/TamaPoke/releases/latest)),
   decomprimilo, copia la cartella `mons` nella radice di una microSD FAT32,
   inserisci la microSD nella scheda e riavviala. Vedi [Scheda SD](#scheda-sd).
6. **Wi-Fi:** scorri in giù fino alle opzioni e tocca **Wi-Fi** (vedi [Wi-Fi](#wi-fi)).

La versione dell'installer ha opzioni neutre: interfaccia in inglese (cambia la lingua nelle
opzioni), ora e meteo del luogo della tua connessione internet (rilevato
appena la scheda è online) o di una città inserita nella pagina Wi-Fi, e
punti chess.com appena inserisci un nome utente in quella stessa pagina.

### Compilare con Arduino

Core Arduino **esp32 3.3.x** (testato con 3.3.10) e queste librerie
(versioni testate):

| Libreria | Versione | Uso |
|---|---|---|
| GFX Library for Arduino | 1.6.9 | display CO5300 via QSPI, framebuffer in PSRAM |
| SensorLib | 0.5.1 | touch CST9217, RTC PCF85063, IMU QMI8658 |
| XPowersLib | 0.3.3 | gestione alimentazione AXP2101 e tasto PWR |
| U8g2 | 2.36.19 | supporto font |
| ArduinoJson | 7.4.3 | chess.com, Open-Meteo, MCP |
| WebSockets (Markus Sattler) | 2.7.2 | Stack-chan / xiaozhi MCP |

Impostazioni scheda: **ESP32S3 Dev Module**, Flash **16MB**, PSRAM **OPI**,
partizione **16M Flash (3MB APP/9.9MB FATFS)**, USB CDC On Boot **Enabled**.

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" --output-dir build .
arduino-cli upload --fqbn "$FQBN" -p /dev/cu.usbmodemXXXX --input-dir build .
```

Le prime 76 mappe di viaggio sono un file in più, [`web/firmware/places.bin`](web/firmware/places.bin), scritto una volta nella
partizione `ffat` (un aggiornamento del firmware lo lascia lì; lo scrive anche l'installer web). Le mappe di tutti i
201 luoghi sono sulla [scheda SD](#scheda-sd). Per scrivere il file:

```bash
esptool --chip esp32s3 --port /dev/cu.usbmodemXXXX write-flash 0x610000 places.bin
```

### Opzioni personali

Nome del proprietario, nome utente chess.com, coordinate meteo e fuso orario vanno in
`config_private.h`, che git ignora (una città o un nome utente inseriti nella
pagina Wi-Fi hanno la precedenza). Copia
[`config_private.example.h`](config_private.example.h) in `config_private.h`
e compilalo. Senza questo file il firmware si compila con valori di esempio neutri da
[`config.h`](config.h) (posizione ricavata dalla connessione, nome utente chess.com
solo dalla pagina Wi-Fi).

| Opzione | Cosa fa |
|---|---|
| `OWNER_NAME` | nome usato in alcune frasi ("Ti adoro, …!", compleanno); massimo 16 byte |
| `CHESS_USER` | nome utente chess.com predefinito; quello inserito nella pagina Wi-Fi ha la precedenza; vuoto = solo dalla pagina Wi-Fi |
| `WX_LAT`, `WX_LON`, `WX_TZ` | posizione per il meteo e fuso orario IANA (`/` scritto come `%2F`); senza questi valori (e senza una città nella pagina Wi-Fi) la scheda ricava la posizione dalla connessione internet |
| `LOCAL_TZ` | stringa del fuso orario POSIX per NTP |
| `TZ_STD_OFFSET_H`, `TZ_DST_NA` | scarto UTC standard in ore, e se vale la regola dell'ora legale di USA/Canada (non usati quando il luogo viene dalla pagina Wi-Fi o dalla connessione: allora l'orologio prende da Open-Meteo lo scarto attuale di quel luogo, ora legale compresa) |
| `MAILBOX_URL`, `MAILBOX_KEY` | casella per la posta con gli amici; ntfy.sh di default, niente da impostare. Per un tuo Cloudflare Worker, il suo indirizzo e la chiave (vedi "Amici" più sotto) |

### Scheda SD

Scarica `tamapoke-sd.zip` dall'[ultima release](https://github.com/Mu-Muu/TamaPoke/releases/latest),
estrailo e copia la sua cartella `mons` nella
radice della scheda SD, così i file finiscono in `/mons/` (circa 320 MB: sprite, sprite shiny,
miniature del Pokédex, i 9 paesaggi delle regioni e le mappe di viaggio). La cartella
[`tools/sdcard/mons`](tools/sdcard/mons) di questo repository contiene le stesse immagini, ma non i
7 file delle mappe di viaggio. Anche `python3 tools/send_sd.py` può inviare i file via USB, ma è lento per il set completo.

**Giochi già? Aggiungi le nuove mappe di viaggio** senza ricominciare da capo. Prima aggiorna il programma
(passo 3 qui sopra, senza spuntare "Erase device"). Poi scegli uno dei due modi:

- **Con il cavo:** lascia la scheda SD al suo posto, apri
  l'[installer web](https://mu-muu.github.io/TamaPoke/web/?lang=it) e premi **Invia le mappe nuove**. Ci vuole circa un minuto e nel frattempo
  lo schermo resta fermo. Non serve riavviare. Se l'invio si interrompe, premi di nuovo il pulsante:
  riprende da quello che manca.
- **Con un lettore di schede:** scarica `tamapoke-maps.zip` dall'[ultima versione](https://github.com/Mu-Muu/TamaPoke/releases/latest)
  e decomprimilo. Spegni la scheda, togli la scheda SD e copia i 7 file **dentro** la cartella `mons`
  della scheda SD. Non sostituire la cartella: contiene le immagini dei Pokémon.
  Rimetti a posto la scheda SD e riaccendi la scheda.

**La scheda SD deve essere FAT32.** Se il TamaPoke non riesce a leggerla, va avanti senza la
scheda SD e non la tocca: formatta la scheda SD in FAT32 su un computer (questo cancella tutto il contenuto della scheda SD),
copia di nuovo i file e riavvia.

**Se lo schermo dice Controlla la scheda SD mentre giochi,** il TamaPoke non è riuscito a leggere le mappe di viaggio. Assicurati che la scheda SD
sia inserita fino in fondo: il TamaPoke riprova da solo e va avanti. Se dice **Inserisci la SD e riavvia**, inserisci
la tua scheda SD e riavvia il TamaPoke.

### Wi-Fi

Nella pagina delle **OPZIONI** tocca **Wi-Fi**. La scheda apre un punto di accesso chiamato
`TamaPoke`: collegati con un telefono e apri `192.168.4.1` (la pagina è nella
lingua della scheda). Inserisci fino a tre reti (per esempio casa, scuola e l'hotspot
di un telefono: la scheda si collega alla più forte che vede; solo 2,4 GHz, quindi
sull'hotspot di un iPhone attiva Massimizza compatibilità; il Wi-Fi pubblico con una pagina di accesso,
come in aeroporti e hotel, non funziona perché la scheda non può accettarla, quindi lì usa l'hotspot
di un telefono) e, se vuoi,
la tua città e il tuo nome utente chess.com. La città imposta il fuso orario dell'orologio
(con l'ora legale) e il meteo; se più luoghi hanno lo stesso nome, aggiungi
lo stato o il paese dopo una virgola (`Springfield, IL`, `Lyon, France`). La
scheda la cerca su [Open-Meteo](https://open-meteo.com/en/docs/geocoding-api)
la prossima volta che è online, mostra "Città salvata" (o "Città non trovata"), e
poi la pagina mostra quale luogo ha trovato. Senza città, una scheda senza una posizione
propria in `config_private.h` (come la versione dell'installer web) la ricava dalla
sua connessione internet con [ipapi.co](https://ipapi.co/) appena è online
(quel servizio vede l'indirizzo IP pubblico della scheda, come ogni sito con cui
comunica). L'orologio segue il fuso orario del telefono che ha salvato questa pagina (la
pagina lo legge dalle impostazioni del telefono), perché l'uscita del provider internet
può essere lontana, anche in un altro fuso orario; in quel caso il meteo arriva dalla
città che dà il nome al fuso orario del telefono (`America/Chicago` → Chicago). Con
una VPN o alcuni hotspot di telefono il luogo può essere sbagliato, e allora una città inserita
qui ha la precedenza. La casella **Regioni facili** serve per un gioco più veloce: una regione apre la successiva appena 10 qualsiasi dei suoi Pokémon sono registrati, invece di tutti quelli comuni e rari (se la disattivi, le regioni già aperte restano aperte). L'ultimo campo, **Controllo vocale Stack-chan**, serve solo
per uno Stack-chan o un altro assistente vocale xiaozhi (vedi
[Stack-chan / xiaozhi](#stack-chan--xiaozhi-facoltativo)); altrimenti lascialo
vuoto. Tutto resta salvato solo sulla scheda e non viene mai più mostrato (la pagina indica solo quali reti sono salvate e mostra la città trovata). Lascia un campo vuoto per tenere ciò che era
salvato prima, oppure scrivi `-` per togliere una rete (nel suo nome), la città (si torna
a quella predefinita, o al luogo trovato dalla connessione), il nome utente o l'indirizzo del controllo vocale. Dopo un nuovo nome utente, la sincronizzazione successiva
registra solo lo stato attuale di quell'account.

## Come si gioca

### Schermate

La schermata principale è il **PRATO**, visto dall'alto: il tuo compagno ci cammina dappertutto, davanti e dietro
alle cose, con gli amici del suo ranch, le uova che hai posato e un cartello per i [viaggi](#viaggi). Segue
la luce, il meteo, le stagioni e le feste. Se vuoi occuparti di un solo
Pokémon, nelle opzioni puoi passare a **VISTA**: il vecchio primo piano del tuo compagno da solo davanti al paesaggio
della sua regione. Finché ci sono uova nel prato o il tuo compagno è in viaggio, vedi comunque il prato o la mappa di viaggio,
e il TamaPoke ti dice quando torna VISTA. (Schiusa, evoluzione e saluti usano sempre quel primo piano.)

Dalla schermata principale:

| Gesto | Apre |
|---|---|
| scorri a **destra** | Pokédex: una copertina per regione, continua a scorrere per la regione successiva, tocca una copertina per aprirne la griglia (su/giù per le pagine, tocca un Pokémon per i dettagli) |
| scorri a **sinistra** | attività: il ranch (pulsante album in basso), il torneo, le sfide, i giochi, gli amici e l'atlante |
| scorri in **su** | la scheda del Pokémon: profilo, abilità, medaglie (scorri a sinistra/destra per le pagine) |
| scorri in **giù** | opzioni: orologio (24 ore, o 12 ore con AM/PM), unità di temperatura (°C/°F), schermata principale (**PRATO**, o **VISTA** per il primo piano del tuo compagno da solo), percentuale della batteria sempre visibile nel prato (all'inizio disattivata), audio (alto, medio, basso o spento), Wi-Fi, lingua, backup (salvane uno ora o ripristinalo), dati, luminosità dello schermo (tre livelli), aggiorna subito gli scacchi, e un lucchetto per il [timer di gioco](#timer-di-gioco-per-i-genitori) dei genitori |
| tocca i **punti** in alto | negozio (oggetti, uova, accessori) |
| **tieni premuto** il Pokémon | mandalo al ranch, oppure liberalo |

Pulsanti in basso: **Cibo** (bacca, dolcetto, medicina), **Gioca**,
**Luce** (dorme / si sveglia) e **Bagno** (pulisce la cacca). L'anello intorno a ogni
pulsante mostra il suo bisogno. Mentre il tuo compagno dorme, Cibo, Gioca e Bagno diventano grigi.

Tocca il tuo compagno per vedere il suo nome, come si sente e la **batteria**. Nel prato la riga in alto
mostra solo l'ora e i tuoi punti; la batteria compare da sola mentre è in carica o sotto il 20%.
Per vedere sempre la percentuale, attiva il pulsante della batteria (**%**) sotto l'orologio nelle opzioni.
(La modalità VISTA mostra sempre la batteria.)

Toccare il Pokémon: tocca per accarezzarlo, strofina avanti e indietro, doppio tocco per farlo
saltellare, tocca la testa o la pancia, fagli il solletico (troppo e si infastidisce), trascinalo
per farlo camminare, disegna un cerchio per farlo girare. Inclinando la scheda cammina in discesa,
appoggiandola a faccia in giù si addormenta, e uno scossone forte gli fa girare la testa.

<table><tr><td align="center"><img src="docs/screenshots/en/tap_pet.png" width="220" alt="Tocca il tuo compagno: nome, umore e batteria"><br>Tocca il tuo compagno: nome, umore e batteria</td><td align="center"><img src="docs/screenshots/en/sleep.png" width="220" alt="Schermata principale (dorme di notte)"><br>Schermata principale (dorme di notte)</td><td align="center"><img src="docs/screenshots/en/card.png" width="220" alt="Scheda del Pokémon"><br>Scheda del Pokémon</td><td align="center"><img src="docs/screenshots/en/settings.png" width="220" alt="Opzioni"><br>Opzioni</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/scene_view.png" width="220" alt="La modalità VISTA (opzioni)"><br>La modalità VISTA (opzioni)</td><td align="center"><img src="docs/screenshots/en/stats.png" width="220" alt="Dati"><br>Dati</td><td align="center"><img src="docs/screenshots/en/standby.png" width="220" alt="Orologio in standby"><br>Orologio in standby</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/activities.png" width="220" alt="Attività (scorri a sinistra)"><br>Attività (scorri a sinistra)</td></tr></table>

### Cure

- Quattro bisogni da 0 a 100: cibo, gioia, energia e igiene. Scendono ogni
  minuto quando è sveglio e molto più lentamente quando dorme. La cacca abbassa l'igiene.
- Un bisogno a 10 o meno conta come una **disattenzione** (al massimo una all'ora).
  Due o più cacche, il sovrappeso o un bisogno a 20 o meno possono farlo
  **ammalare**: dagli la medicina, altrimenti ogni 2 ore da malato conta come una disattenzione. Se
  resta malato e sveglio per 10 minuti prende da solo una medicina dallo zaino.
  Non spende mai i tuoi punti: senza medicine nello zaino resta
  malato finché non gliene dai una.
- Se tutti e quattro i bisogni restano a 0 per un'ora, compare un pulsante per la fuga.
- **Notte:** se la luce è ancora accesa, si addormenta da solo alle 23:00 e
  si sveglia alle 07:00. Anche spegnere lo schermo con PWR lo fa dormire, e
  solo un'altra pressione di PWR lo riaccende: nel frattempo i tocchi vengono ignorati, così
  non si sveglia in tasca (se l'hai appoggiato a faccia in giù, basta anche girarlo
  a faccia in su).
- **A batteria:** dopo 5 minuti senza che nessuno lo tocchi, lo schermo si spegne
  da solo e lui si addormenta, proprio come se avessi premuto PWR, così i suoi
  bisogni calano appena mentre sei via. Premi PWR per svegliarlo. Collegato alla corrente, lo
  schermo resta acceso e mostra invece l'orologio in standby.
- **Cura da solo:** quando è collegato alla corrente e nessuno lo tocca per 10 minuti,
  riporta a 50 ogni bisogno sotto 40, uno al minuto, e non
  si ammala. Lo fa in silenzio: niente animazioni, niente suoni, e l'orologio
  in standby resta acceso. Questo non conta come cura tua.
- **Caratteri** (estratti alla schiusa, una menta del negozio ne estrae uno nuovo): tranquillo,
  goloso, giocoso, pulito, pigro. Un bisogno scende un po' più in fretta e la sua cura
  preferita rende di più.

<table><tr><td align="center"><img src="docs/screenshots/en/care_feed.png" width="220" alt="La pappa"><br>La pappa</td><td align="center"><img src="docs/screenshots/en/care_bath.png" width="220" alt="Bagno"><br>Bagno</td><td align="center"><img src="docs/screenshots/en/care_pat.png" width="220" alt="Carezza sulla testa"><br>Carezza sulla testa</td></tr></table>

### Crescita

- L'evoluzione dipende dall'**età**, uguale per ogni linea: la prima a 3 giorni, la
  seconda a 5 giorni. Ogni disattenzione la ritarda di 2 ore e tutti i bisogni devono
  essere a 40 o più. Quando è pronto, un pulsante permette di evolverlo o di mantenere la
  forma attuale.
- Il **livello** segue l'evoluzione: in ogni stadio sale fino al livello a cui quella
  specie si evolve nei giochi (Bulbasaur 16, Ivysaur 32) proprio quando deve
  evolversi. Nella forma finale, o mentre aspetta di evolversi, guadagna un livello
  ogni 4 ore, fino a 100. Medaglie di livello a 10, 20 e 30.
- Nella forma finale, dopo **7 giorni** chiede di riposarsi (puoi scegliere di restare
  insieme ancora un po'). Poi va al **ranch**, dove puoi riprenderlo quando vuoi;
  l'album conserva la pagina, e schiudi un nuovo uovo.
- **Abilità** (0-100, niente lotte): la forza (POZIONE FOR) rallenta il calo di energia
  fino al 50%, la velocità (POZIONE VEL) rallenta il calo di gioia fino al 50%, e
  la resistenza cresce di 1 ogni 3 ore di buone cure (lo schermo spento conta di
  giorno; il sonno notturno e le luci spente la mettono in pausa) e riduce la probabilità di
  ammalarsi fino al 60%. La POZIONE RES non si vende: compare nell'erba
  della schermata principale e nelle cacce al tesoro di **Giochi**, e aspetta nella pagina
  del raccolto dello zaino. Nel torneo e nelle sfide delle palestre ciascuna aiuta dove
  contano le sue statistiche: la forza con Attacco, la velocità con Velocità, la resistenza con PS e
  Difesa.

<table><tr><td align="center"><img src="docs/screenshots/en/abilities.png" width="220" alt="Abilità"><br>Abilità</td><td align="center"><img src="docs/screenshots/en/medals.png" width="220" alt="Medaglie"><br>Medaglie</td></tr></table>

### Punti e negozio

Si parte con 10 punti. Le cure di base sono gratis.

- **chess.com** (una volta impostato un nome utente nella pagina Wi-Fi o in
  `CHESS_USER`): sincronizzato una volta al giorno a mezzanotte, alla
  successiva accensione, o con **AGGIORNA**. Una partita con 10+ minuti di tempo base o una
  partita giornaliera dà 10 punti per una vittoria, 7 per un pareggio e 5 per una sconfitta; le partite
  senza orologio (bot) non contano. Un nuovo record rapid o giornaliero dà 20, ogni nuovo centinaio in rapid
  50, un nuovo record di tattica o Puzzle Rush 10. La prima sincronizzazione, e la prima dopo
  aver cambiato nome utente, registra solo i tuoi punteggi attuali.
- **Passi** dall'accelerometro, anche a schermo spento (non quando la
  scheda è spenta con una pressione lunga): 1 punto ogni 1000 passi (al massimo 5 al giorno),
  e altri 10 il giorno in cui arrivi a 10.000. Un iPhone può inviare il proprio conteggio
  (vedi [Passi da un iPhone](#passi-da-un-iphone)); vale il più alto dei due.
- Completare il Pokédex di una regione: 200 punti, una corona e un uovo leggendario shiny
  di quella regione.
- Un piccolo raccolto quotidiano dal ranch dopo le 07:00.
- **Premi da casa**: l'iPhone di un genitore può dare punti per qualsiasi cosa (faccende,
  lettura, una bella giornata), quanti ne vuole il genitore (vedi [Premi dall'iPhone di un genitore](#premi-dalliphone-di-un-genitore)).

| Oggetto | Punti |
|---|---|
| Dolcetto (gioia e cibo, ma fa ingrassare) | 2 |
| Medicina | 3 |
| Pozione forza / pozione velocità | 5 l'una |
| Pozione uovo (un uovo nel prato aspetta un giorno in meno; una al giorno per uovo) | 20 |
| Megapietra (anche con un oro nel torneo, una al giorno) | 150 |
| Menta (dà al tuo compagno una nuova natura a caso) | 50 |
| Amuleto shiny | 50 |
| Caramella shiny (rende subito shiny il tuo compagno) | 500 |
| Uovo comune / raro / leggendario (1 / 3 / 7 giorni per schiudersi) | 10 / 50 / 300 |
| Accessori (fiocco, fiore, basco, cappello da strega, cilindro, corona) | 15-80 |

Tocca un uovo nello zaino per posarlo nel prato, fino a tre alla volta. Le lune
accanto sono i giorni rimasti; i giorni cambiano alle 07:00. Un uovo pronto saltella e non
si guasta mai: toccalo per schiuderlo. Il piccolo diventa il tuo compagno, e il vecchio gioca con
lui per un po' e poi va al ranch. (Senza compagno e con il ranch vuoto, un uovo
si apre subito con tre tocchi.) La prima volta che accendi la scheda ogni giorno
trovi un uovo comune.

<table><tr><td align="center"><img src="docs/screenshots/en/yard_eggs.png" width="220" alt="Uova nel prato"><br>Uova nel prato</td><td align="center"><img src="docs/screenshots/en/hatch.png" width="220" alt="La schiusa"><br>La schiusa</td><td align="center"><img src="docs/screenshots/en/hatch_play.png" width="220" alt="Il piccolo incontra il vecchio compagno"><br>Il piccolo incontra il vecchio compagno</td></tr></table>

Scorri a sinistra nel negozio per lo zaino, poi il **raccolto** (quello che ottieni da [Giochi](#giochi)), poi gli accessori, poi il registro dei punti.

Ogni acquisto chiede prima conferma (SI / NO), e così tutto ciò che in [Giochi](#giochi) costa punti.

Il **registro dei punti** è l'ultima pagina del negozio (oppure tocca i punti in alto nel negozio): questa settimana
giorno per giorno, punti guadagnati (verde) e spesi (arancione), da dove arrivano (scacchi, passi, hockey, premi da casa, altro) e
dove sono andati (negozio, giochi), e la settimana scorsa. Ogni lunedì la schermata principale mostra un breve riassunto della
settimana scorsa.

<table><tr><td align="center"><img src="docs/screenshots/en/shop.png" width="220" alt="Negozio"><br>Negozio</td><td align="center"><img src="docs/screenshots/en/bag.png" width="220" alt="Zaino"><br>Zaino</td><td align="center"><img src="docs/screenshots/en/accessories.png" width="220" alt="Accessori"><br>Accessori</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/shop_confirm.png" width="220" alt="Conferma prima di comprare"><br>Conferma prima di comprare</td><td align="center"><img src="docs/screenshots/en/points_book.png" width="220" alt="Registro dei punti"><br>Registro dei punti</td></tr></table>

### Sorprese nell'erba

Ogni tanto un ciuffo d'erba si muove sul terreno della schermata principale: toccalo per
scoprire cosa nasconde. Uno al giorno (due dolcetti, una medicina, una pozione o un
uovo comune), uno a settimana da lunedì (un uovo raro, un amuleto shiny o due pozioni: resistenza più forza o velocità,
con scintille blu) e uno al mese (un uovo leggendario, una Megapietra o
cinque pozioni uovo, con scintille dorate). Il più prezioso compare per primo. Non
danno mai punti.

<table><tr><td align="center"><img src="docs/screenshots/en/grass.png" width="220" alt="Un ciuffo d'erba che si muove"><br>Un ciuffo d'erba che si muove</td></tr></table>

### Viaggi

Tocca il **cartello** in basso a destra nel prato per
partire. Ogni giorno alle 07:00 il tuo compagno arriva in un altro dei 201 luoghi: città, spiagge,
foreste, grotte, deserti e cime innevate, ognuno con un suo luogo simbolo. Visiti solo
luoghi delle regioni che hai aperto.

- Un riquadro ti dice dove sei arrivato. Tocca il **luogo simbolo** per il timbro del posto.
- **Atlante:** la sesta riga in Attività (scorri a sinistra) ha una pagina per ogni regione di viaggio. Un puntino
  rosso è un luogo con il suo timbro, un anello bianco uno che hai visitato e un puntino grigio uno ancora da
  scoprire. Una bandierina mostra dove si trova oggi il tuo compagno, e una nuvola copre le regioni non ancora
  aperte. Tocca la mappa per le cartoline dei luoghi che hai visitato. I timbri sono solo da
  collezione: non danno punti.
- Ogni luogo ha il suo meteo, e anche lì cambiano la luce, le stagioni e le feste.
  (In una grotta non piove mai.)
- Le tue uova, i visitatori quotidiani dal ranch, il cibo, il gioco e la posta viaggiano con te.
- Un uovo ricorda dove l'hai posato: i Pokémon adatti a quel luogo, e in misura
  minore al suo meteo e all'ora del giorno, hanno più probabilità di nascere.
- Per tornare a casa, tocca il pulsante **A CASA**. Ci vuole un giorno: la scheda chiede prima, e
  sei a casa la mattina dopo alle 07:00. Fino ad allora puoi cambiare idea.

Le mappe sono pixel art originale e stanno sulla [scheda SD](#scheda-sd). Le prime 76 sono anche
nella memoria della scheda stessa, quindi puoi visitare quei luoghi anche se sulla scheda SD mancano le mappe di viaggio.
L'ultima riga della pagina delle opzioni ti dice se sulla scheda SD ci sono tutte: **Mappe di viaggio 6/6**. Se un file manca o è vecchio, quella riga ne indica il nome:
aggiungi di nuovo le mappe come spiegato in [scheda SD](#scheda-sd).

<table><tr><td align="center"><img src="docs/screenshots/en/travel_arrive.png" width="220" alt="Arrivo in un posto nuovo"><br>Arrivo in un posto nuovo</td><td align="center"><img src="docs/screenshots/en/travel_map.png" width="220" alt="Una mappa di viaggio e il suo luogo simbolo"><br>Una mappa di viaggio e il suo luogo simbolo</td></tr><tr><td align="center"><img src="docs/screenshots/en/map_book.png" width="220" alt="Atlante"><br>Atlante</td><td align="center"><img src="docs/screenshots/en/postcard.png" width="220" alt="Una cartolina con il suo timbro"><br>Una cartolina con il suo timbro</td></tr></table>

### Pokédex, ranch e album

- Le 9 regioni si aprono in ordine: la successiva si apre quando ogni
  specie comune e rara della precedente è stata registrata. Le uova portano
  solo specie delle regioni aperte. Con **Regioni facili** spuntato nella
  pagina Wi-Fi, bastano 10 specie registrate qualsiasi di una regione per
  aprire la successiva; se poi si disattiva, le regioni già aperte
  restano aperte.
- Il **ranch** tiene sulla scheda SD i compagni che ci mandi. Continuano a
  crescere piano (a un terzo della velocità finché non hanno l'età per evolversi,
  poi a un decimo, e senza evolversi), tornano in salute e
  a volte passeggiano sulla schermata principale. Le specie al ranch non escono
  dalle uova né dalle evoluzioni. Il ranch tiene un esemplare per specie: se ce n'è
  già uno, un altro della stessa specie non può entrare (puoi invece liberarlo).
  Tocca il cuore nella pagina di un Pokémon del ranch per renderlo preferito: i preferiti
  vengono prima nella pagina del Ranch (gli altri seguono nell'ordine del Pokédex) e quando scegli
  i Pokémon per le palestre e i Giochi.
- **Amici a casa:** nel prato, tre Pokémon del ranch
  tengono compagnia a turno al tuo compagno. Vengono scelti ogni giorno alle 07:00.
  Insieme giocano, si dividono le bacche e coltivano ortaggi, un passo al giorno. Ogni
  tanto litigano, ma fanno sempre pace entro un minuto, prima se tocchi
  la nuvola di pioggia o li accarezzi tutti e due. Quando si conoscono già un po', se accarezzi lo stesso Pokémon tre volte di fila, l'altro
  può ingelosirsi: accarezza anche lui. Più tempo passano insieme, più
  diventano amici: tocca l'ospite per vedere i suoi cuori. I buoni amici stanno più vicini, mangiano
  insieme e dormono fianco a fianco. Le amicizie sono salvate sulla scheda SD.
- L'**album** tiene una pagina per ogni compagno che se n'è andato, con date, livello,
  medaglie e come è finita.
- Un **backup** del gioco viene scritto sulla SD una volta al giorno (i dati del Wi-Fi
  non sono inclusi). Nelle opzioni apri **BACKUP** e tocca **SALVA ORA** per salvare
  una copia nuova. **RIPRISTINA** riporta il gioco a quel backup, compagno compreso.
  Entrambi i pulsanti chiedono conferma. Se il compagno attuale non è quello del backup
  (un'altra specie, o un altro Pokémon della stessa specie) e il ranch non ne ha
  della sua specie, prima va al ranch, così non lo perdi.
- **Passare a un'altra scheda:** tocca **SALVA ORA** sulla vecchia scheda. Installa il firmware sulla nuova
  scheda, poi inserisci la SD della vecchia (contiene anche il ranch, l'album
  e le foto degli amici). Se la SD ha un backup, la schermata dell'iniziale mostra
  **RIPRISTINA** con la sua data. Toccalo e conferma senza scegliere un iniziale.
  Poi imposta il Wi-Fi, così l'orologio è giusto. Quando la nuova scheda funziona bene,
  cancella la vecchia con l'installer web, così due schede non condividono lo stesso gioco.

<table><tr><td align="center"><img src="docs/screenshots/en/dex_cover.png" width="220" alt="Copertina della regione"><br>Copertina della regione</td><td align="center"><img src="docs/screenshots/en/dex_locked.png" width="220" alt="Regione bloccata"><br>Regione bloccata</td><td align="center"><img src="docs/screenshots/en/dex_grid.png" width="220" alt="Griglia della regione"><br>Griglia della regione</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/dex_detail.png" width="220" alt="Scheda del Pokédex"><br>Scheda del Pokédex</td><td align="center"><img src="docs/screenshots/en/farm.png" width="220" alt="Ranch"><br>Ranch</td><td align="center"><img src="docs/screenshots/en/album.png" width="220" alt="Album"><br>Album</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_garden.png" width="220" alt="Amici a casa: l'orto"><br>Amici a casa: l'orto</td></tr></table>

### Torneo

Scorri a sinistra dalla schermata principale e tocca **Torneo**, poi scegli una delle undici prove. Il tuo
compagno gareggia contro due Pokémon estratti a caso, nell'impianto di ogni
prova. Nessuno tocca e nessuno lotta: la gara si svolge da sola.

Chi va bene dipende da com'è ogni Pokémon: le statistiche della sua specie (ogni prova
le pesa a modo suo), i suoi geni e l'allenamento, lo stadio evolutivo, la
Megaevoluzione (+15%) e il tipo. Gli avversari hanno geni e allenamento casuali, e ogni
prova ha un po' di fortuna, quindi il più forte non vince sempre.

| Prova | Cosa conta | Bonus di tipo | Impianto |
|---|---|---|---|
| Corsa 100m | velocità | Elettro +15%, Lotta +10% (Roccia, Acciaio -10%) | pista di atletica con tribune |
| Ostacoli | velocità e salto | Lotta +15%, Coleottero +10% (Roccia, Acciaio -10%) | pista con ostacoli |
| Nuoto 50m | velocità e fiato | Acqua +25%, Ghiaccio +10% (Fuoco, Roccia -15%) | piscina con corsie |
| Salto lungo | forza e velocità | Lotta, Volante +15% (Roccia, Acciaio -10%) | rincorsa, asse e buca di sabbia |
| Salto alto | forza | Volante +25%, Psico +15% (Roccia, Acciaio -15%) | asticella e materasso |
| Pesi | forza e stabilità | Lotta +20%, Acciaio, Roccia +15% (Volante, Folletto, Coleottero -10%) | palco con riflettori |
| Scalata | forza e velocità | Roccia +20%, Terra +15%, Coleottero +10% (Acqua, Acciaio -10%) | parete d'arrampicata |
| Tuffi | tecnica | Acqua +20%, Psico, Volante, Folletto +10% (Fuoco, Roccia -15%) | piattaforma e piscina |
| Pattini | velocità | Ghiaccio +25%, Folletto +10% (Fuoco -15%) | pista di pattinaggio |
| Fiaccola | fiato | Fuoco +25%, Drago +10% (Acqua, Ghiaccio -10%) | strada di città |
| Campestre | un po' di tutto | Buio, Spettro +15%, Veleno, Erba +10% (Acciaio, Roccia -10%) | sentiero nel bosco con tronchi |

Una medaglia d'oro lo rallegra e, la prima di ogni giorno, dà una **Megapietra**.
Gareggiare lo stanca un po'; non può partecipare se dorme, se sta male o se è molto stanco.

<table><tr><td align="center"><img src="docs/screenshots/en/tournament_menu.png" width="220" alt="Torneo"><br>Torneo</td><td align="center"><img src="docs/screenshots/en/tournament_race.png" width="220" alt="Fiaccola"><br>Fiaccola</td><td align="center"><img src="docs/screenshots/en/tournament_podium.png" width="220" alt="Podio"><br>Podio</td></tr></table>

### Sfide

Scorri a sinistra dalla schermata principale e tocca **Sfide**. Ogni regione ha 8 palestre (72 in
tutto) con i capipalestra e le medaglie dei giochi, e tre Pokémon che ogni capopalestra
ha usato nell'anime. Resta sport, non lotte: ogni palestra sceglie le tre
prove più adatte al suo tipo, ed è una gara a squadre 3 contro 3.

- La tua squadra è il tuo compagno più due Pokémon scelti dal ranch (lì ne servono
  almeno due). Prima di iniziare puoi cambiare chi fa quale prova; il
  capopalestra mette ognuno dei suoi dove rende meglio.
- Ogni prova è uno contro uno: vincine due su tre e la medaglia è tua.
- Le palestre si aprono con la loro regione e vanno in ordine: serve la medaglia di quella
  precedente. Un tentativo per palestra al giorno.
- Ogni palestra è più difficile della precedente: i Pokémon dei capipalestra hanno geni migliori e
  più allenamento. Alcune squadre troppo forti nelle loro prove (quella di Dandel,
  per esempio) sono state indebolite, così un ranch ben allevato può vincere ogni lega.
- Le medaglie 2, 4 e 6 di una regione danno anche un uovo raro, la medaglia 8 un uovo leggendario.
- Con tutte le 8 medaglie si apre la **Lega** della regione: i Superquattro e poi il
  Campione, uno dopo l'altro (un tentativo al giorno). La prima vittoria dà un
  uovo leggendario e un Cromamuleto.

La lista delle palestre è anche il portamedaglie: scorri a sinistra/destra per cambiare regione.

<table><tr><td align="center"><img src="docs/screenshots/en/gyms_list.png" width="220" alt="Palestre e medaglie"><br>Palestre e medaglie</td><td align="center"><img src="docs/screenshots/en/gyms_detail.png" width="220" alt="Una palestra"><br>Una palestra</td><td align="center"><img src="docs/screenshots/en/gyms_lineup.png" width="220" alt="Squadra"><br>Squadra</td></tr></table>

### Giochi

Dalla schermata principale scorri a sinistra e tocca **Giochi**. Ci sono quattro attività e
ogni tipo ne ha una. Il tuo compagno ci va se è del tipo giusto (sveglio, in salute
e non troppo stanco); altrimenti ne scegli uno del tipo giusto dal ranch, quindi
conviene collezionare tipi diversi.

| Attività | Tipi | Costo | Come | Cosa ottieni |
|---|---|---|---|---|
| Frutteto | Erba, Coleottero, Terra, Veleno, Folletto | 8 per aiuola | 3 aiuole in tempo reale: pianta, annaffia una volta (matura in 12 h, 24 h se non annaffiata), raccogli | 2-3 frutti |
| Pesca | Acqua, Ghiaccio, Drago | 5 | lancia, poi tocca quando il galleggiante va giù | pesci, perle, ogni tanto un uovo di tipo Acqua |
| Miniera | Roccia, Acciaio, Lotta, Fuoco | 10 | tocca la roccia finché non si rompe | frammenti di Megapietra (10 fanno una pietra), a volte un uovo fossile |
| Tesoro | Normale, Volante, Elettro, Psico, Spettro, Buio | 8 | parte per un'ora, poi lo ritiri | dolcetti, medicine, pozioni, un accessorio, raramente un amuleto shiny |

I Giochi **costano punti e non ne danno mai**: i punti arrivano sempre dagli scacchi. Gli
scacchi portano anche fortuna nello stesso giorno: se hai giocato, una cosa in più da ogni
attività; se hai vinto, le scoperte rare sono due volte più probabili.

- I **frutti** aumentano l'allenamento: frutto forza, frutto resistenza e frutto velocità
  +3 ciascuno, il frutto d'oro +3 a tutti e tre e gioia piena. Fino a 3 al giorno per
  Pokémon aumentano qualcosa (dopo sono solo una merenda). L'allenamento aiuta nel
  torneo e nelle sfide, e anche i Pokémon del ranch possono mangiare frutti (toccane uno
  in alto nella loro pagina del ranch), perché nelle sfide i compagni usano il proprio allenamento.
- Il **pesce** lo sazia, una **perla** lo rende felicissimo. Pesci e frutti sono anche nel
  menu **Cibo** (una seconda riga, quando ne hai).
- Mentre il compagno è a caccia di tesori, la schermata principale mostra un cartello
  con i minuti che mancano.

<table><tr><td align="center"><img src="docs/screenshots/en/fun_list.png" width="220" alt="Giochi"><br>Giochi</td><td align="center"><img src="docs/screenshots/en/fun_orchard.png" width="220" alt="Frutteto"><br>Frutteto</td><td align="center"><img src="docs/screenshots/en/fun_fishing.png" width="220" alt="Pesca"><br>Pesca</td></tr></table>

### Amici: incontri e posta

Quando anche un amico ha un TamaPoke, i due possono fare amicizia. Scorri a sinistra nella schermata principale e tocca **AMICI**: **VICINI** è in
alto e sotto trovi la lista dei tuoi amici. Entrambi i dispositivi devono avere questo firmware o uno più recente.

**Vicini (dispositivi uno accanto all'altro)**: aprite entrambi **VICINI** e ogni dispositivo trova l'altro quando sono vicini.
Tocca l'altro dispositivo e dite sì su entrambi; i due schermi mostrano lo stesso codice di 4 cifre e, se coincide,
siete amici. Finché la pagina è aperta i dispositivi parlano direttamente via radio (ESP-NOW) e il Wi-Fi di casa si ferma;
torna quando la pagina si chiude o dopo 3 minuti senza attività.

**Nomi**: gli amici ti vedono con il nome scritto sull'etichetta bianca in alto nella pagina **AMICI**. Toccala
per scegliere il tuo, fino a 11 lettere. Gli amici lo ricevono al prossimo incontro o al prossimo aggiornamento,
quando anche il loro dispositivo ha una versione con questa funzione. Due amici con lo stesso nome? Aprine uno e
tocca il nome in alto per dargli un soprannome; lo mostra solo il tuo dispositivo. Per tornare al nome
originale, svuota la casella e tocca **OK**.

Con un amico vicino:

- **GIOCA**: i due Pokémon corrono, si rincorrono e ballano insieme; quando i bambini toccano ciascuno il proprio Pokémon nello stesso momento, si battono il cinque.
- **REGALO**: scegli qualcosa dallo zaino; parte solo se l'amico lo accetta, altrimenti torna indietro.
- **SCAMBIA**: ogni bambino sceglie un Pokémon dal suo ranch, entrambi vedono la coppia e, quando tutti e due dicono sì, si scambiano. Solo Pokémon del ranch (mai il compagno), due specie diverse e mai una specie che l'altro dispositivo ha già: al ranch, come compagno, nell'uovo o in visita altrove (compare "<friend> ce l'ha già"). I Pokémon a caccia di tesori sono in grigio. Un messaggio perso o un amico che si allontana non fanno mai perdere un Pokémon: al massimo entrambi ne tengono una copia.
- **GARA e SFIDE insieme**: una gara del torneo con un terzo rivale a caso; in una sfida chi invita porta due Pokémon e il compagno dell'amico è il terzo. Se vincete insieme, entrambi i dispositivi ricevono un regalo di squadra (un uovo, fino a 3 al giorno; se nessuno dei due aveva mai vinto lì, un uovo raro, o leggendario nella Lega, più un frutto d'oro), e ciascuno ottiene anche la medaglia se quella sfida è aperta sul suo dispositivo. I risultati pari condividono lo stesso posto sul podio, così entrambi i dispositivi mostrano lo stesso ordine.
- **FOTO**: una per amico al giorno, la prima volta che vi incontrate, salvata sulla scheda SD e mostrata nella pagina dell'amico. Il Pokédex segna anche le specie cresciute da un amico (non contano come cresciute da te).

**Posta (quando siete lontani)**: dopo il primo incontro, i due dispositivi conoscono la cassetta postale l'uno dell'altro. Nella lista **AMICI**
un amico a cui puoi scrivere mostra "Visite, posta, regali"; se invece mostra "Prima incontratevi" (per esempio un amico conosciuto
prima che esistesse la posta), serve prima un altro incontro in **VICINI**. Tocca l'amico e scegli:

- **VISITA**: il tuo compagno va sul suo schermo. Il suo dispositivo dice di chi è il Pokémon venuto a trovarlo, e il tuo
  compagno resta lì 3 minuti. Ti serve un compagno (non un uovo) e puoi visitare ogni amico fino a 3 volte al giorno.
- **CARTOLINA**: scegli un postino (il tuo compagno o un Pokémon del tuo ranch; porta solo la cartolina e
  non lascia il tuo ranch), poi una tra 12 frasi e uno tra 8 disegni. Le frasi: Ciao! · Mi manchi! ·
  Giochiamo! · A domani! · Buongiorno! · Sogni d'oro! · Grazie! · Ce la puoi fare! · Buon
  compleanno! · Che bella giornata! · Vinto a scacchi oggi! · Ho un Pokémon evoluto!
- **REGALO**: scegli un postino, poi un oggetto dallo zaino. Esce dallo zaino quando lo spedisci.
- **Invita a casa**: invita il Pokémon dell'amico a stare da te per un giorno intero, un pigiama party o una giornata di lavoro (vedi sotto).
- **VOCE**: tieni premuto il pulsante e parla, fino a 10 secondi. Quando lo lasci, riascolti il messaggio: tocca **Invia**, oppure **Rifai** per registrarlo di nuovo. Un postino lo porta come una cartolina. Questa riga appare solo se il dispositivo del tuo amico ha la versione 2026.12.25 o successiva e una casella di posta privata (vedi sotto): ntfy.sh, che è gratuito, è troppo piccolo per le voci. Entrambi i dispositivi devono avere una microSD.

Il dispositivo chiede conferma prima di spedire, poi dice "Spedito! Arriva al prossimo invio". Entrambi i dispositivi devono avere il Wi-Fi. La posta
parte e arriva al prossimo aggiornamento: ogni 15 minuti con l'USB, insieme al meteo a batteria, o prima con
**AGGIORNA** in fondo alla pagina degli amici. La riga dell'amico mostra quante cartoline e quanti regali sono
ancora in viaggio; se ce ne sono troppi in attesa, il dispositivo ti chiede di aspettare un po'.

Sul dispositivo dell'amico il postino entra nella schermata principale e aspetta con una busta o un pacco regalo finché
qualcuno lo tocca ("Tocca: apri"). Mostra la cartolina o il regalo, resta 3 minuti e se ne va; il regalo finisce
nello zaino. Cartoline e regali vengono rispediti ogni 4 ore finché il dispositivo dell'amico non conferma l'arrivo; una visita viene
spedita una volta sola. Un regalo non confermato entro 14 giorni torna nel tuo zaino ("Un regalo è tornato nello
zaino"). Puoi avere fino a 4 amici. Incontri e posta **non danno punti**.

**Invita a casa (un soggiorno più lungo)**: tocca **Invita a casa** nella pagina dell'amico e scegli uno dei tre soggiorni. Ognuno
si può mandare solo in certi orari (fuori orario compare "Dalle 7:00") e il suo pulsante mostra quando l'ospite
tornerebbe a casa. Gli orari si arrotondano all'ora intera successiva.

| Soggiorno | Invito tra | L'amico risponde entro | Torna a casa |
| --- | --- | --- | --- |
| Un giorno intero | 7:00 e 20:00 | 12 ore dopo | 24 ore dopo il sì |
| Un pigiama party | 12:00 e 21:30 | 22:00 | 9:00 della mattina dopo |
| Al lavoro | 6:00 e 14:00 | 15:00 | 17:00, o 2 ore dopo il sì se è più tardi |

L'invito viaggia come una cartolina. Sul dispositivo dell'amico lo porta un postino ("<friend> invita il tuo
Pokémon!"); l'amico tocca **Scegli** e decide chi va (il suo compagno o un Pokémon del ranch), oppure **Più tardi**.
I Pokémon a caccia di tesori non possono andare. Se va il compagno, il dispositivo ne chiede uno nuovo (**Scegli il nuovo
compagno**), quindi al ranch serve un altro Pokémon che prenda il suo posto. Mentre è via resta nel suo ranch
(se lo tocchi dice "<Pokémon> è da <friend>") e non si può scambiare. Alla fine del soggiorno torna a casa al
ranch, entra nella schermata principale e dice "Sono a casa!" e cosa ha fatto.

Da te l'ospite arriva al prossimo aggiornamento ("Da <friend> arriva <Pokémon> in visita!") e gira per la
schermata principale con il tuo compagno. Toccalo per giocare insieme: una partita a palla nel giorno intero (tocca la palla per calciarla),
un muro da costruire nella giornata di lavoro (tocca la pila di mattoni) e, nel pigiama party, dalle 19:00, due lettini accanto a una
lampada (tocca la lampada); prima di quell'ora giocano a palla, e ogni volta che il tuo compagno dorme vanno a letto
anche loro. Giocare con un ospite tira su il tuo compagno una volta al giorno, ma non dà punti. Quando il tempo è finito dice
"Ciao!" e torna a casa, e sul suo dispositivo racconta com'è andata: i gol fatti, i mattoni posati o i
lettini.

Un invito alla volta: niente nuovi inviti mentre uno aspetta risposta o un ospite è da te, e 24 ore tra un
invito e l'altro. Se l'amico dice **Più tardi** o non risponde in tempo, puoi invitare di nuovo subito. Per
invitare ti serve un compagno (non un uovo, non a caccia di tesori). Nessuno cambia padrone: l'ospite è solo
in visita e torna sempre al suo ranch. Entrambi i dispositivi devono avere questo firmware (2026.12.04 o più recente).

La posta passa da una cassetta postale su internet, [ntfy.sh](https://ntfy.sh) di base (gratis, senza account). Tutto è
cifrato e firmato con la chiave creata quando i due dispositivi si sono collegati, così la cassetta vede solo rumore. Per usare
una cassetta tua, pubblica il Cloudflare Worker gratuito in [`tools/mailbox-worker`](tools/mailbox-worker/README.md) e
imposta `MAILBOX_URL` e `MAILBOX_KEY` in `config_private.h`. Gli amici appartengono al salvataggio, non al dispositivo: sposta un
salvataggio su un altro dispositivo e i tuoi amici lo riconoscono ancora.

<table><tr><td align="center"><img src="docs/screenshots/en/friends.png" width="220" alt="Amici"><br>Amici</td><td align="center"><img src="docs/screenshots/en/friends_meet.png" width="220" alt="Vicini"><br>Vicini</td><td align="center"><img src="docs/screenshots/en/friends_menu.png" width="220" alt="Un amico vicino"><br>Un amico vicino</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_play.png" width="220" alt="Giocare insieme"><br>Giocare insieme</td><td align="center"><img src="docs/screenshots/en/friends_mail.png" width="220" alt="Arriva un postino"><br>Arriva un postino</td><td align="center"><img src="docs/screenshots/en/friends_card.png" width="220" alt="Cartolina"><br>Cartolina</td></tr></table>

### Megaevoluzione

Usa una **Megapietra** dallo zaino: le 41 specie che hanno sprite Mega in PMD
SpriteCollab (Charizard X, Mewtwo Y, Gengar, Lucario, Rayquaza...) megaevolvono
per 24 ore, poi tornano normali. Restano Mega al ranch e quando le scegli
da lì per la squadra delle sfide. Se il tuo compagno non ha una forma Mega, la pietra
è grigia nello zaino e non si può toccare. Gli sprite sono `mons/mNNN.bin` sulla SD (`tools/pack_pmd.py mega`).
Alcune Mega dei giochi, come Blastoise o Charizard Y, non ci sono ancora perché
mancano i loro sprite; la guida sul sito elenca quelle disponibili.

### Passi da un iPhone

La scheda può prendere i passi del giorno dall'app Salute dell'iPhone (comodo quando la
scheda resta a casa). Deve essere sul Wi-Fi di casa, collegata alla corrente o accesa a batteria
(schermo acceso: prima premi PWR; quando lo schermo si spegne da solo va offline per risparmiare la
batteria); il telefono sulla stessa rete. Il codice è nella pagina dei dati (OPZIONI → DATI → "Codice
passi tel.").

Nell'app **Shortcuts**: Automation → New Automation → **Time of Day** (per
esempio 9:00 PM, ogni giorno) → Run Immediately, con queste azioni:

1. **Find Health Samples** dove Type è **Steps** e Start Date è **Today**.
2. **Calculate Statistics**: **Sum** degli Health Samples.
3. **Get Contents of URL**: `http://tamapoke.local/steps?n=` + la Sum + `&k=` + il tuo codice.

La prima volta iOS chiede di consentire l'accesso alla rete locale: consentilo. I dati di Salute sono
bloccati mentre il telefono è bloccato, quindi scegli un orario in cui di solito è in uso (o
esegui il comando a mano). La scheda tiene il valore più alto tra il conteggio del telefono e
il suo, così niente viene contato due volte.

### Allenamento di hockey da un iPhone

Un secondo comando invia i minuti di allenamento di hockey (su un SuperDeker o qualsiasi
altra cosa): **1 punto ogni 5 minuti, fino a 6 al giorno**. Più sessioni nello stesso giorno si sommano,
la schermata principale mostra i minuti e i punti di oggi, e il libro dei punti ha una
riga "hockey". Tienilo sul telefono di un genitore, così i punti restano onesti.

Nell'app **Shortcuts**, un nuovo comando con:

1. **Ask for Input**: tipo **Number**, domanda "Minuti di allenamento di hockey?".
2. **Get Contents of URL**: `http://tamapoke.local/hockey?min=` + Provided Input + `&k=` + il tuo codice (lo stesso dei passi).
3. **Show Result** (facoltativo): la scheda risponde `{"ok":true,"min":15}`.

Stesse condizioni dei passi: scheda collegata alla corrente o accesa, telefono sul Wi-Fi di casa.

### Premi dall'iPhone di un genitore

Un terzo comando permette a un genitore di dare punti per quello che vuole (faccende, lettura,
una bella giornata): **da 0 a 100 punti alla volta, senza limite giornaliero**. La scheda si sveglia e
mostra "PREMIO" con i punti, e il libro dei punti ha una riga "premio". Tienilo sul
telefono di un genitore.

Nell'app **Shortcuts**, un nuovo comando con:

1. **Ask for Input**: tipo **Number**, domanda "Quanti punti? (1-10)".
2. **Get Contents of URL**: `http://tamapoke.local/reward?pts=` + Provided Input + `&k=` + il tuo codice (lo stesso dei passi).
3. **Show Result** (facoltativo): la scheda risponde `{"ok":true,"pts":5}`.

Stesse condizioni dei passi: scheda collegata alla corrente o accesa, telefono sullo stesso Wi-Fi della scheda.

### Timer di gioco per i genitori

Un genitore può scegliere quanto tempo si gioca e quanto riposa poi la scheda. Scorri in giù per aprire
le opzioni e tocca il **lucchetto**:

1. La prima volta, scegli un codice genitore di 4 cifre e inseriscilo due volte. Non può essere il codice passi del telefono, perché quello i bambini lo vedono nella pagina dei dati.
2. Scegli **Gioco** (fino a 4 ore, oppure **Pausa subito**) e **Pausa** (da 5 minuti a 12 ore), poi tocca **AVVIA**.

La scheda avvisa quando mancano 5 minuti e quando manca 1 minuto. Poi si blocca: lo schermo mostra il tuo
compagno che dorme e quanto manca per poter giocare di nuovo, e funziona solo il lucchetto in basso,
per finire prima la pausa con il codice. Nel frattempo qualcuno si prende cura del tuo compagno. Se uno scambio,
una sfida in palestra con un amico o qualcos'altro è a metà, la pausa aspetta fino a 3 minuti che finisca.

Riavviare la scheda o cambiare l'ora non accorcia la pausa. Dopo 5 codici sbagliati di fila
bisogna aspettare un minuto.

Funziona anche da un telefono, dopo aver scelto il codice sulla scheda (stesse condizioni dei passi):

- `http://tamapoke.local/timer?play=30&rest=60&k=` + il codice genitore: 30 minuti di gioco, poi 60 di pausa. `play=0` fa iniziare subito la pausa.
- `http://tamapoke.local/timer?off=1&k=` + il codice genitore: lo ferma.

Hai dimenticato il codice? Collega la scheda a un computer, apri una console seriale a 115200 baud e invia
`TIMER CLEAR`. Cancella il timer e il codice; il tuo gioco resta.

<table><tr><td align="center"><img src="docs/screenshots/en/play_timer.png" width="220" alt="Tempo di gioco"><br>Tempo di gioco</td><td align="center"><img src="docs/screenshots/en/rest_time.png" width="220" alt="Ora di riposo"><br>Ora di riposo</td></tr></table>

### Mondo e alimentazione

- Meteo da Open-Meteo: ogni ora quando è collegata alla corrente, ogni 3 ore a batteria
  (non tra le 00:00 e le 06:00). Pioggia, neve, nebbia e temporali si vedono sullo schermo e
  cambiano l'umore in base al tipo; alba e tramonto decidono il giorno e la notte.
- Stagioni, feste (Capodanno, Capodanno lunare, Festa delle Lanterne, San Valentino,
  Pasqua, Festa della mamma e del papà, Barche Drago, Festa del Canada, metà autunno,
  Ringraziamento, Halloween, Natale) e un compleanno (da impostare via seriale con
  `BDAY month day`).
- **Orologio a riposo:** se è collegata alla corrente e nessuno la tocca per 90 secondi, lo schermo mostra
  un grande orologio con la data e il meteo.
- L'ora arriva da NTP all'avvio e ogni ora.

<table><tr><td align="center"><img src="docs/screenshots/en/scene_snow_night.png" width="220" alt="Notte di neve"><br>Notte di neve</td><td align="center"><img src="docs/screenshots/en/scene_christmas.png" width="220" alt="Natale"><br>Natale</td><td align="center"><img src="docs/screenshots/en/scene_halloween.png" width="220" alt="Halloween"><br>Halloween</td></tr></table>

### Stack-chan / xiaozhi (facoltativo)

La scheda non parla direttamente con il robot né con il modello linguistico: uno
Stack-chan (o qualsiasi altro dispositivo xiaozhi) usa il servizio vocale xiaozhi,
e xiaozhi dà a ogni agente un endpoint MCP a cui possono collegarsi strumenti esterni. Copialo
dalla pagina MCP dell'app dell'assistente (ha questo aspetto:
`wss://api.xiaozhi.me/mcp/?token=...`) e incollalo in **Stack-chan voice control** nella
pagina Wi-Fi. Quale modello usi l'agente (Qwen, DeepSeek...) non fa differenza.

Con quell'endpoint salvato e l'alimentazione USB, la scheda resta online come
server MCP. Un agente xiaozhi (per esempio su uno Stack-chan) può allora controllare
lo stato del Pokémon e dargli da mangiare, giocarci, fargli il bagno, metterlo a letto o svegliarlo,
dargli dolcetti o medicine, riferire i punti scacchi e i progressi del Pokédex, comprare oggetti
economici ed elencare il ranch.

## Sviluppo

```bash
./test/run_tests.sh            # host tests (C++)
python3 test/test_tools.py     # sketch and tool checks
python3 tools/test_i18n_formats.py
```

- Font cinese, giapponese e coreano: `tools/make_zh_font.py` genera `zhfont.h`
  dai file BDF WenQuanYi del repository U8g2 (`tools/font/bdf`), con
  solo i caratteri davvero disegnati. Eseguilo di nuovo dopo aver aggiunto testo cinese,
  giapponese o coreano.
- Font russo: `tools/make_cyr_font.py` genera `cyrfont.h` dal font cirillico 5x8
  della libreria Arduino U8g2 (`src/clib/u8g2_fonts.c`), con un
  punto quadrato al posto di quello a forma di croce.
- Immagini delle regioni: `tools/make_regions.py` genera `regions.h` e gli sfondi `bgN.bin`
  da `tools/assets/regions_source.png`.
- Dati del Pokédex: generati da PokéAPI (`tools/gen_dex*.py`).
- Console seriale a 115200 baud per il debug, per esempio `HEALTH`, `STATS`,
  `SHOT` (copia dello schermo), `WX`, `SYNC`.
- Prima di pubblicare, `tools/privacy_check.py` controlla ciò che verrebbe caricato cercando
  i valori di `config_private.h` e di un eventuale `.privacy_denylist` locale.
  Può girare come hook `pre-push`.
- Sito web: `website/` è un sito statico Next.js (`npm ci && npm run build`, risultato
  in `website/out`). Il workflow Website lo pubblica su GitHub Pages insieme
  all'installer (`web/`). Il suo torneo usa una versione di `sport.h`: dopo aver
  modificato `sport.h`, esegui `bash website/scripts/check-sport.sh` per confrontare le due.
- La CI non parte per modifiche che toccano solo `website/`, `web/`, `docs/` o
  file Markdown.

## Riconoscimenti

- Progetto originale: [socquique/TamaPoke](https://github.com/socquique/TamaPoke)
  di Quique Tortosa e collaboratori.
- Sprite: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
  (CC BY-NC 4.0; riconoscimenti per ogni sprite nel suo `tracker.json`).
- Dati e nomi delle specie: [PokéAPI](https://pokeapi.co).
- Font cinese, giapponese e coreano: WenQuanYi Bitmap Song, dal repository
  [U8g2](https://github.com/olikraus/u8g2).
- Font russo: X11 misc-fixed 5x8 (pubblico dominio), da U8g2.
- Nomi delle medaglie in altre lingue: WikiDex, Poképédia, PokéWiki, Pokémon Central
  Wiki, la Pokémon Wiki coreana (Fandom) e Bulbapedia.
- Dati meteo di [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0).
- Dati degli scacchi dall'[API Published-Data di chess.com](https://www.chess.com/news/view/published-data-api).
- Librerie: Arduino_GFX (moononournation), SensorLib e XPowersLib (Lewis
  He), U8g2 (olikraus), ArduinoJson (Benoît Blanchon), WebSockets (Markus
  Sattler).
- Paesaggi delle regioni: generati con l'IA per questo progetto.

## Licenza

- Codice: CC BY-NC-ND 4.0 dal 21 dicembre 2026, vedi [LICENSE](LICENSE).
  Solo per uso personale: puoi costruirlo, giocarci e regalarne copie non
  modificate, ma non puoi venderlo, vendere schede o kit che lo usano, farti
  pagare per installarlo o condividere versioni modificate. Le copie pubblicate
  prima mantengono la loro licenza (MIT fino al 28 novembre 2026, CC BY-NC-SA 4.0
  fino alla versione 2026.12.20), e le righe che vengono ancora dal progetto
  originale v1.18 con licenza MIT restano
  MIT.
- Sprite (`tools/sdcard/mons`): CC BY-NC 4.0, da PMD SpriteCollab. Non
  usarli a fini commerciali.
- Il case 3D del progetto originale su MakerWorld: CC BY-NC-SA. Il modello 3D del sito
  (`website/public/models/tamapoke_case.glb`) è ricavato da questo, con la stessa
  licenza; vedi [website/case3d](website/case3d/README.md).
- I nomi e i personaggi Pokémon appartengono ai rispettivi proprietari.
