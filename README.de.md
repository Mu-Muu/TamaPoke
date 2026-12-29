<div align="center">

<img src="docs/banner.png" alt="TamaPoke auf dem runden Bildschirm: Standby-Uhr, Haustierkarte, der Garten (Hauptbildschirm), Pokédex-Regionsbild und Shop" width="100%">

# TamaPoke with Chess

Ein sanftes Pokémon-Haustier, das von echten **chess.com**-Partien lebt.<br>
Spiele Schach, sammle Punkte und gib sie für Bonbons, Eier und Tränke für einen Begleiter aus, der über Tage heranwächst<br>
in einem kleinen Pixelgarten, mit Freunden von seiner Farm, Eiern, die in ihrem eigenen Tempo schlüpfen, und jeden Morgen einem neuen Ort zum Besuchen.

[![chess.com](https://img.shields.io/badge/chess.com-games%20%E2%86%92%20points-81B64C?logo=chessdotcom&logoColor=white)](#warum-dieses-projekt)
[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://mu-muu.github.io/TamaPoke/web/?lang=de)
[![Pokémon](https://img.shields.io/badge/Pok%C3%A9mon-1025-FFCB05)](#in-zahlen)
[![Animationsbilder](https://img.shields.io/badge/animation%20frames-97%2C162-8E6BD8)](#in-zahlen)
[![Board](https://img.shields.io/badge/board-ESP32--S3%20AMOLED%201.75-E7352C?logo=espressif&logoColor=white)](#hardware)
[![UI](https://img.shields.io/badge/UI-11%20languages-4C9BE8)](README.zh-CN.md)

**[chess.com-Punkte](#warum-dieses-projekt)** · **[In Zahlen](#in-zahlen)** · **[Unterschiede](#unterschiede-zum-original)** · **[Hardware](#hardware)** · **[Gehäuse](#3d-gedrucktes-gehäuse)** · **[Bauen und flashen](#bauen-und-flashen)** · **[So wird gespielt](#spielanleitung)**

[English](README.md) · [简体中文](README.zh-CN.md) · [Español](README.es.md) · [Français](README.fr.md) · **Deutsch** · [Italiano](README.it.md) · [Português](README.pt.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Nederlands](README.nl.md)

<a href="https://mu-muu.github.io/TamaPoke/?lang=de#build"><img src="docs/demo.gif" alt="Das echte Gerät im Gehäuse auf einem Schreibtisch: ein verschneiter Weihnachtsabend im Garten, und das Haustier bekommt einen Snack" width="360"></a>

</div>

**[Website](https://mu-muu.github.io/TamaPoke/?lang=de)**: Brüte ein Ei aus, löse ein Schachrätsel und laufe ein Rennen im Browser, und sieh dir einen [Clip vom echten Gerät](https://mu-muu.github.io/TamaPoke/?lang=de#build) an. Neu im Spiel? Lies den **[Spielerleitfaden](https://mu-muu.github.io/TamaPoke/guide/?lang=de)**.

**[Im Browser installieren](https://mu-muu.github.io/TamaPoke/web/?lang=de)** (Chrome oder Edge auf einem Computer, kein Arduino nötig).

Ein virtuelles Pokémon-Haustier für das **Waveshare ESP32-S3-Touch-AMOLED-1.75** (rundes
466×466-AMOLED mit Touch). Es begann als Ableger von
[socquique/TamaPoke](https://github.com/socquique/TamaPoke) v1.18 und wird seitdem
eigenständig weiterentwickelt, als langsamere, sanftere Lebenssimulation: alle **1025** Arten, eine Oberfläche in **elf
Sprachen**, keine Kämpfe und ein Haustier, das über Tage in seinem eigenen Garten
aufwächst, wo Freunde von seiner Farm zum Spielen kommen, Eier schlüpfen und Reisen beginnen.

> [!IMPORTANT]
> **Nur für den privaten Gebrauch.** Du darfst es nachbauen und selbst damit spielen. Es zu
> verkaufen, Geräte oder Bausätze damit zu verkaufen, Geld für die Installation zu verlangen und
> veränderte Versionen weiterzugeben ist nicht erlaubt. Der Code steht unter CC BY-NC-ND 4.0; die Sprites stammen
> aus PMD SpriteCollab (CC BY-NC 4.0). Pokémon ist © Nintendo / Creatures /
> GAME FREAK / The Pokémon Company; dieses Projekt ist weder mit ihnen verbunden noch
> von ihnen unterstützt. Siehe [Danksagung](#danksagungen) und [Lizenz](#lizenz).

## In Zahlen

| | |
|---|---|
| **1.025** | Pokémon im Pokédex, aus neun Regionen. 983 davon sind animiert und können aufgezogen werden. |
| **97.162** | Animationsbilder in 16.098 Animationen: Laufen, Schlafen, Essen, Hüpfen… Alle gezeichnet von den Künstlern von [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab). |
| **973 + 41** | Shiny-Formen und Mega-Formen |
| **201** | Reiseziele auf eigenen Pixel-Art-Karten. Dämmerung, Nacht, Regen und Winter geben ihnen 1.275 verschiedene Ansichten. |
| **72** | Arenen, dazu Top Vier und ein Champ in jeder der neun Regionen |
| **11** | Sportdisziplinen, 13 Feiertage und 15 Medaillen |
| **11** | Sprachen, mit jeweils 696 Bildschirmtexten |
| **1.324** | automatisierte Tests, die die Spielregeln prüfen |

Per Skript aus den Dateien von Version 2026.12.29 gezählt. Die übrigen 42 Pokémon haben noch
keine animierten Sprites: Sie haben im Pokédex nur eine Nummer und einen Namen.

## Warum dieses Projekt

Ich habe das für meine Tochter gebaut. Sie liebt Schach, aber wie jedes Kind verliert sie
manchmal die Lust am Üben. Deshalb lebt dieses Haustier vom Schach: Die Partien, die sie auf
chess.com spielt, werden zu Punkten, und mit den Punkten kauft sie Bonbons, Tränke, Eier und
Accessoires für ihren Begleiter.

**Auf chess.com spielen → das Gerät synchronisiert jede Nacht → Punkte kaufen Bonbons, Eier und
Tränke → am nächsten Morgen jubelt das Haustier über die Partien von gestern.**

- Nur echte Partien zählen: Partien mit 10+ Minuten Grundzeit oder Tagespartien.
  Blitz, Bullet und Partien gegen Bots zählen nicht. Ein Sieg bringt 10 Punkte, ein Remis 7
  und eine Niederlage 5 (eine verlorene Partie lehrt so viel wie eine gewonnene), und neue persönliche
  Bestwerte (Wertung, Taktik, Puzzle Rush) bringen Boni, so lohnt sich das Üben.
- Alles andere bringt nur ein paar Punkte (Schritte, eine kleine
  Farm-Ernte), sodass Schach der wichtigste Weg zum Punktesammeln bleibt.
- Die Grundpflege (Essen, Spielen, Baden, Schlafen) ist immer kostenlos. Ohne Schach
  leidet das Haustier nie; Schachspielen macht sein Leben nur reicher.
- Das Gerät synchronisiert einmal pro Nacht, und am nächsten Tag jubelt das Haustier über
  die Partien von gestern („3 Spiele gewonnen!“).
- Es liest nur die öffentlichen Daten von chess.com für einen Benutzernamen (die
  [Published-Data API](https://www.chess.com/news/view/published-data-api)):
  kein Login, kein Passwort, und es wird nie etwas auf chess.com gepostet.
- Der Benutzername kommt auf die Wi-Fi-Einrichtungsseite des Geräts (siehe [Wi-Fi](#wi-fi)),
  so sammelt auch die Version aus dem Web-Installer Schachpunkte. Wenn du die Firmware
  selbst baust, kannst du in `config_private.h` auch einen Standardwert setzen (siehe
  [Persönliche Einstellungen](#persönliche-einstellungen)).

## Unterschiede zum Original

| | Original v1.18 | TamaPoke with Chess |
|---|---|---|
| Arten | Gen 1 (151) | Gen 1-9 (1025), eine Pokédex-Seite pro Region |
| Sprachen | 8 | 11: Englisch, vereinfachtes Chinesisch, Spanisch, Französisch, Deutsch, Italienisch, Portugiesisch, Japanisch, Koreanisch, jeweils mit den offiziellen Namen der Pokémon, Arenaleiter und Orden, dazu Russisch und Niederländisch (mit den englischen Namen) |
| Heranwachsen | +1 Level pro Stunde, Entwicklung nach Level, Kampfwerte, Ball-Minispiel | Entwicklung nach Alter mit passenden Leveln, ein Tag Mega-Entwicklung, Wesen, Krankheit, Fähigkeiten, keine Kämpfe |
| Turnier | — | elf Disziplinen gegen zwei zufällige Pokémon (Bahn, Becken, Sprünge, Gewichte, Klettern, Tauchen, Eislauf, Fackellauf, Crosslauf), entschieden nach Werten und Typ, ohne Kämpfe |
| Arenen | — | 8 Arenen pro Region (72), 3-gegen-3-Teamwettkämpfe gegen die Arenaleiter und ihre Anime-Pokémon, Orden, Top Vier und Champ |
| Spaß | — | Obstgarten, Angeln, Mine und Schatzsuche nach Typ; kosten Schachpunkte, bringen Früchte fürs Training, Eier und Mega-Stein-Splitter |
| Freunde | — | zwei Geräte nebeneinanderlegen und Freunde werden: zusammen spielen, Geschenke, Farm-Pokémon tauschen, Fotos, Rennen und Arenen zusammen; getrennt: Besuche, Postkarten, Geschenke, Sprachnachrichten (mit eigenem Postfach) und Einladungen für einen ganzen Tag, eine Übernachtung oder einen Arbeitstag (alles verschlüsselt) |
| Eigenständig | — | Verhaltensplaner, Sprechblasen, Selbstpflege beim Laden |
| Sammlung | Pokédex-Galerie, Serie, Bindung, Medaillen | dazu Farm, Album, Statistikseite, Accessoires |
| Punkte | — | chess.com-Partien, Schritte (auch vom iPhone), Hockeytraining, Regionsbelohnungen → Shop und Spaß |
| Hauptbildschirm | Hintergründe nach Biom und Tageszeit | ein Pixelgarten von oben (die alte Nahansicht gibt es noch in den Optionen) |
| Gartenleben | — | drei Farm-Freunde zu Hause mit 29 gemeinsamen Szenen, Eier mit Brutzeit, Reisen zu 201 eigenen Orten, ein Kartenbuch mit Stempeln und Postkarten |
| Welt | — | echtes Wetter, Sonnenauf- und -untergang, Jahreszeiten, Feiertage, Regionslandschaften |
| Eltern | — | ein Spielzeit-Timer: eine Weile spielen, dann sperrt sich das Gerät für eine Pause; nur der Elterncode beendet sie früher |
| Extras | Akku, Dimmen, Web-Installer | dazu Standby-Uhr, NTP-Zeit, SD-Backup (täglich oder auf Wunsch), optionale Stack-chan-Steuerung |

## Hardware

- [ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  (Standard oder -G; laut Original kommt die „-B“-Version in einem Gehäuse, das
  nicht passt, und das „1.75C“ ist ein anderes Board).
- Eine microSD-Karte (FAT32) für Sprites, Reisekarten, Farm, Album und Backups.
- Optional: ein 3.7-V-LiPo mit MX1.25-Stecker (Polarität prüfen) und ein kleiner
  Lautsprecher am MX1.25-Lautsprecheranschluss.
- Optional: das 3D-gedruckte Pokéball-Gehäuse aus dem Original
  ([MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)),
  mit 3 M2×4-mm-Schrauben und 4 Scheibenmagneten (6×2 mm). Siehe
  [3D-gedrucktes Gehäuse](#3d-gedrucktes-gehäuse).

### 3D-gedrucktes Gehäuse

Das Gehäuse ist der Poké Ball des Originalprojekts auf
[MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi),
ein Remix von [„Pokeball“ von yoyothechicken](https://makerworld.com/es/models/839922-pokeball).
Das Board sitzt in der roten oberen Hälfte, der Bildschirm ist zu dir geneigt; der
optionale Akku und der Lautsprecher kommen in die weiße untere Hälfte. Druckdateien und
Druckeinstellungen findest du auf der MakerWorld-Seite. Die Firmware-Schritte dort gelten für das
Originalprojekt: Für dieses hier nimm den [Web-Installer](#web-installer).

Neben den gedruckten Teilen (zwei Hälften, ein Scharnierring, die Abdeckung für den Einschaltknopf, der
Knopf und die 4 Passstifte) brauchst du:

- 3 Schrauben M2×4 mm und einen kleinen Kreuzschlitz-Schraubendreher
- 4 Scheibenmagnete, 6×2 mm
- etwas Kleber für den Knopf
- optional: einen LiPo-Akku von etwa 42 × 25.5 × 11 mm und einen Lautsprecher von etwa
  30.5 × 20.5 × 6.7 mm (die Maße laut MakerWorld-Seite); ein gerades
  USB-C-Kabel lädt ihn durch den Schlitz an der Seite, ohne den Ball zu öffnen

Zusammenbau:

1. **Zuerst flashen und die SD-Karte vorbereiten**, solange das Board gut erreichbar ist
   (siehe [Bauen und flashen](#bauen-und-flashen)).
2. **Board:** in die obere Hälfte legen, der Bildschirm zeigt durch das
   Fenster nach außen, und mit den 3 Schrauben M2×4 mm befestigen. Nur so fest anziehen, bis das Board
   nicht mehr wackelt. Vorsichtig einsetzen: Das Flexkabel des Bildschirms nie
   knicken oder daran ziehen, sonst kann das Display kaputtgehen.
3. **Einschaltknopf** (nur bei der Druckvariante „externer Einschaltknopf“): die
   gedruckte Abdeckung über die PWR-Taste des Boards setzen.
4. **Akku und Lautsprecher** (optional): in ihre Fächer in der unteren
   Hälfte legen und an die Anschlüsse BAT und SPK des Boards stecken.
5. **Passstifte:** die 4 Stifte in die Löcher im Rand drücken, die beiden 8-mm-Stifte
   hinten und die beiden 6-mm-Stifte vorne.
6. **Magnete:** die 4 Magnete in ihre Vertiefungen drücken. Prüfe, ob sich die beiden
   Hälften anziehen, bevor du etwas klebst.
7. **Scharnier:** jede Hälfte auf den Scharnierring klipsen. Der Print-in-Place-Ring ist die
   einfache Wahl; dreht er sich nicht frei, druck den anderen Ring und steck ein kurzes
   Stück 1.75-mm-Filament als Scharnierstift hindurch. Jetzt öffnet sich der Ball
   wie eine Muschel, und die Magnete halten ihn zu.
8. **Knopf:** den inneren Knopf in den äußeren drücken und auf eine der
   Hälften kleben.

## Bauen und flashen

Am einfachsten geht es mit dem [Web-Installer](#web-installer): Du brauchst nur
einen Browser. Wer die Firmware selbst bauen will: siehe [Mit Arduino bauen](#mit-arduino-bauen).

### Web-Installer

1. Öffne am Computer den [Web-Installer](https://mu-muu.github.io/TamaPoke/web/?lang=de)
   in **Chrome** oder **Edge** (andere Browser können nicht mit USB-Geräten sprechen).
2. Schließ das Board mit einem USB-C-Kabel an, klick auf **TamaPoke installieren** und wähle den
   Port des Boards. Das dauert etwa eine Minute.
3. **Erase device:** nur bei einem neuen Board ankreuzen oder bei einem, auf dem andere
   Firmware lief. **Beim Update nicht ankreuzen:** Dann schreibt der Installer nur
   das Programm, und Haustier, Punkte, Freunde und WLAN bleiben erhalten. Angekreuzt
   löscht es das ganze Board, samt Haustier.
4. Kein Port zu sehen? Probier ein anderes Kabel (manche laden nur) oder halte **BOOT**
   beim Einstecken gedrückt.
5. **SD-Karte:** klick auf derselben Seite auf **SD-Dateien herunterladen** (oder hol dir
   `tamapoke-sd.zip` aus dem
   [neuesten Release](https://github.com/Mu-Muu/TamaPoke/releases/latest)),
   entpacke es, kopiere den Ordner `mons` ins Hauptverzeichnis einer FAT32-microSD-Karte, steck
   die Karte ins Board und starte es neu. Siehe [SD-Karte](#sd-karte).
6. **WLAN:** nach unten zu den **OPTIONEN** wischen und **WI-FI** antippen (siehe [WLAN](#wi-fi)).

Die Installer-Version hat neutrale Einstellungen: englische Oberfläche (Sprache in den
**OPTIONEN** ändern), Uhrzeit und Wetter für den Ort deiner Internetverbindung (wird ermittelt,
sobald das Board online ist) oder für eine Stadt, die du auf der WI-FI-Seite eingibst, und
chess.com-Punkte, sobald du auf derselben Seite einen Benutzernamen einträgst.

### Mit Arduino bauen

Arduino-Core **esp32 3.3.x** (getestet mit 3.3.10) und diese Bibliotheken
(getestete Versionen):

| Bibliothek | Version | Verwendet für |
|---|---|---|
| GFX Library for Arduino | 1.6.9 | CO5300-Display über QSPI, Framebuffer im PSRAM |
| SensorLib | 0.5.1 | CST9217-Touch, PCF85063-RTC, QMI8658-IMU |
| XPowersLib | 0.3.3 | AXP2101-Energieverwaltung und PWR-Taste |
| U8g2 | 2.36.19 | Schriftunterstützung |
| ArduinoJson | 7.4.3 | chess.com, Open-Meteo, MCP |
| WebSockets (Markus Sattler) | 2.7.2 | Stack-chan / xiaozhi MCP |

Board-Einstellungen: **ESP32S3 Dev Module**, Flash **16MB**, PSRAM **OPI**,
Partition **16M Flash (3MB APP/9.9MB FATFS)**, USB CDC On Boot **Enabled**.

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" --output-dir build .
arduino-cli upload --fqbn "$FQBN" -p /dev/cu.usbmodemXXXX --input-dir build .
```

Die ersten 76 Reisekarten sind eine weitere Datei, [`web/firmware/places.bin`](web/firmware/places.bin), die einmal in
die Partition `ffat` geschrieben wird (ein Firmware-Update lässt sie dort; der Web-Installer schreibt sie auch). Die Reisekarten aller
201 Orte liegen auf der [SD-Karte](#sd-karte). So schreibst du die Datei:

```bash
esptool --chip esp32s3 --port /dev/cu.usbmodemXXXX write-flash 0x610000 places.bin
```

### Persönliche Einstellungen

Name des Besitzers, chess.com-Benutzername, Wetterkoordinaten und Zeitzone kommen in
`config_private.h`, die von git ignoriert wird (eine Stadt oder ein Benutzername von der
WI-FI-Seite hat Vorrang). Kopiere
[`config_private.example.h`](config_private.example.h) nach `config_private.h`
und fülle sie aus. Ohne sie baut die Firmware mit neutralen Beispielwerten aus
[`config.h`](config.h) (Standort aus der Verbindung, chess.com-Benutzername
nur von der WI-FI-Seite).

| Einstellung | Was sie bewirkt |
|---|---|
| `OWNER_NAME` | Name, der in ein paar Sätzen vorkommt („Hab dich lieb, …!“, Geburtstag); max. 16 Bytes |
| `CHESS_USER` | Standard-Benutzername für chess.com; einer von der WI-FI-Seite hat Vorrang; leer = nur von der WI-FI-Seite |
| `WX_LAT`, `WX_LON`, `WX_TZ` | Wetterort und IANA-Zeitzone (`/` als `%2F` geschrieben); ohne sie (und ohne Stadt auf der WI-FI-Seite) ermittelt das Board seinen Standort aus der Internetverbindung |
| `LOCAL_TZ` | POSIX-Zeitzonen-String für NTP |
| `TZ_STD_OFFSET_H`, `TZ_DST_NA` | normale UTC-Abweichung in Stunden und ob die Sommerzeitregel der USA/Kanadas gilt (nicht genutzt, wenn der Ort von der WI-FI-Seite oder aus der Verbindung kommt: dann übernimmt die Uhr die aktuelle Abweichung dieses Ortes von Open-Meteo, Sommerzeit inklusive) |
| `MAILBOX_URL`, `MAILBOX_KEY` | Postfach für Post mit Freunden; standardmäßig ntfy.sh, nichts einzustellen. Für einen eigenen Cloudflare Worker dessen Adresse und Schlüssel (siehe „Freunde“ unten) |

### SD-Karte

Lade `tamapoke-sd.zip` aus dem
[neuesten Release](https://github.com/Mu-Muu/TamaPoke/releases/latest) herunter, entpacke die Datei und kopiere den Ordner `mons` ins
Hauptverzeichnis der SD-Karte, sodass die Dateien in `/mons/` landen (etwa 320 MB: Sprites, Shiny-Sprites,
Pokédex-Vorschaubilder, die 9 Regionslandschaften und die Reisekarten). Der Ordner
[`tools/sdcard/mons`](tools/sdcard/mons) in diesem Repository enthält dieselben Bilder, aber nicht die
7 Dateien mit den Reisekarten. `python3 tools/send_sd.py` kann Dateien auch per USB schicken, für alle Dateien ist das aber langsam.

**Du spielst schon? Dann füge die neuen Reisekarten hinzu**, ohne von vorn anzufangen. Aktualisiere zuerst das Programm
(Schritt 3 oben, ohne Häkchen bei „Erase device“). Wähle dann einen der beiden Wege:

- **Mit dem Kabel:** Lass die SD-Karte im Gerät, öffne den
  [Web-Installer](https://mu-muu.github.io/TamaPoke/web/?lang=de) und drücke auf **Neue Reisekarten senden**. Das dauert etwa eine Minute, und der
  Bildschirm steht solange still. Ein Neustart ist nicht nötig. Falls die Übertragung unterbrochen wird, drücke noch einmal auf den Button: Es
  geht mit dem weiter, was noch fehlt.
- **Mit einem Kartenleser:** Lade `tamapoke-maps.zip` aus dem
  [neuesten Release](https://github.com/Mu-Muu/TamaPoke/releases/latest) herunter und entpacke die Datei. Schalte das Gerät
  aus, nimm die SD-Karte heraus und kopiere die 7 Dateien **in** den Ordner `mons` auf der SD-Karte. Ersetze den Ordner
  auf keinen Fall: Darin liegen die Pokémon-Bilder. Stecke die SD-Karte wieder ein und schalte das Gerät an.

**Die Karte muss FAT32 sein.** Kann das Board sie nicht lesen, läuft es ohne die
Karte weiter und lässt sie unverändert: Formatiere sie am Computer als FAT32 (dabei werden alle Daten auf der SD-Karte gelöscht), kopiere die Dateien
erneut und starte neu.

**Wenn beim Spielen „Prüf die SD-Karte“ auf dem Bildschirm steht,** konnte das Board die Reisekarten nicht lesen. Schieb die SD-Karte
ganz in ihren Steckplatz, bis sie richtig sitzt: Das Board versucht es von selbst noch einmal und läuft weiter. Steht dort **SD-Karte rein, neu starten**, steck
deine SD-Karte ein und starte das Board neu.

### Wi-Fi

Tippe in den Optionen auf **WI-FI**. Das Gerät öffnet einen Zugangspunkt namens
`TamaPoke`; verbinde ein Handy damit und öffne `192.168.4.1` (die Seite ist in der
Sprache des Geräts). Trage bis zu drei Netzwerke ein (zum Beispiel Zuhause, Schule und einen
Handy-Hotspot: Das Gerät verbindet sich mit dem stärksten, das es sieht; nur 2,4 GHz, also
beim iPhone-Hotspot „Kompatibilität maximieren“ einschalten; öffentliches WLAN mit Anmeldeseite,
wie an Flughäfen und in Hotels, klappt nicht, weil das Gerät sie nicht bestätigen kann, nutze dort also einen
Handy-Hotspot) und optional
deine Stadt und deinen chess.com-Benutzernamen. Die Stadt bestimmt die Zeitzone der Uhr
(mit Sommerzeit) und das Wetter; teilen sich mehrere Orte den Namen, füge
Bundesstaat oder Land nach einem Komma an (`Springfield, IL`, `Lyon, France`). Das
Gerät sucht sie bei [Open-Meteo](https://open-meteo.com/en/docs/geocoding-api),
sobald es wieder online ist, zeigt „Stadt geändert“ (oder „Stadt unbekannt“), und die
Seite zeigt dann, welchen Ort es gefunden hat. Ohne Stadt ermittelt ein Gerät ohne eigenen Standort
in `config_private.h` (wie die Version aus dem Web-Installer) den Ort
über seine Internetverbindung mit [ipapi.co](https://ipapi.co/), sobald es online ist
(dieser Dienst sieht die öffentliche IP-Adresse des Geräts, wie jede Seite, mit der es
spricht). Die Uhr folgt der Zeitzone des Handys, das diese Seite gespeichert hat (die
Seite liest sie aus den Einstellungen des Handys), denn der Internetausgang des Anbieters
kann weit weg liegen, sogar in einer anderen Zeitzone; dann kommt das Wetter aus
der Stadt, nach der die Zeitzone des Handys benannt ist (`America/Chicago` → Chicago). Mit
VPN oder bei manchen Handy-Hotspots kann der Ort falsch sein; dann hat eine hier eingetragene Stadt
Vorrang. Das Kästchen **Leichte Regionen** ist für ein schnelleres Spiel: Eine Region
öffnet die nächste, sobald 10 beliebige ihrer Pokémon registriert sind, statt aller
häufigen und seltenen (schon offene Regionen bleiben offen, wenn es aus ist). Das letzte Feld, **Stack-chan-Sprachsteuerung**, ist nur
für einen Stack-chan oder einen anderen xiaozhi-Sprachassistenten (siehe
[Stack-chan / xiaozhi](#stack-chan--xiaozhi-optional)); sonst lass es
leer. Alles wird nur auf dem Gerät gespeichert und nie wieder angezeigt (die Seite
markiert nur, welche Netzwerke gespeichert sind, und zeigt die gefundene Stadt). Lass ein Feld leer, um das
bisher Gespeicherte zu behalten, oder gib `-` ein, um ein Netzwerk (in seinem Namen), die Stadt (zurück zum
Standard oder zum Ort aus der Verbindung), den Benutzernamen oder den Endpunkt der Sprachsteuerung zu löschen. Nach einem neuen Benutzernamen erfasst der nächste Sync
nur den aktuellen Stand dieses Kontos.

## Spielanleitung

### Bildschirme

Der Hauptbildschirm ist der **Garten**, von oben gesehen: Dein Partner läuft überall herum, vor und hinter
Dingen, mit den Freunden von seiner Farm, den Eiern, die du hingelegt hast, und einem Wegweiser zum [Reisen](#reisen). Er
folgt dem Licht, dem Wetter, den Jahreszeiten und den Feiertagen. Wenn du dich nur um ein
Pokémon kümmern willst, stellst du in den Optionen auf **NATUR** um: die alte Nahansicht deines Partners allein vor der Landschaft
seiner Region. Solange Eier im Garten liegen oder dein Partner auf Reisen ist, siehst du weiterhin den Garten oder die Reisekarte,
und das Board sagt dir, wann die Ansicht NATUR zurückkommt. (Schlüpfen, Entwicklung und Abschied nutzen immer diese Nahansicht.)

Vom Hauptbildschirm aus:

| Geste | Öffnet |
|---|---|
| nach **rechts** wischen | Pokédex: ein Titelbild pro Region, weiterwischen zur nächsten Region, auf ein Titelbild tippen öffnet sein Raster (hoch/runter zum Blättern, auf ein Pokémon tippen für Details) |
| nach **links** wischen | Abenteuer: die Farm (Album-Knopf unten), das Turnier, die Arenen, Spaß, Freunde und das Kartenbuch |
| nach **oben** wischen | die Karte deines Pokémon: Profil, Werte, Medaillen (links/rechts wischen zum Blättern) |
| nach **unten** wischen | Optionen: Uhr (24 Stunden oder 12 Stunden mit AM/PM), Temperatureinheit (°C/°F), Hauptbildschirm (**GARTEN** oder **NATUR** für die Nahansicht deines Partners allein), Akkustand in Prozent immer im Garten anzeigen (anfangs aus), Ton (laut, mittel, leise oder aus), Wi-Fi, Sprache, Backup (jetzt speichern oder laden), Statistik, Bildschirmhelligkeit (drei Stufen), Schach jetzt syncen, und ein Vorhängeschloss für den [Spielzeit-Timer](#spielzeit-timer-für-eltern) der Eltern |
| oben auf die **Punkte** tippen | Shop (Items, Eier, Accessoires) |
| **lange drücken** auf dein Pokémon | auf die Farm schicken oder freilassen |

Knöpfe unten: **Füttern** (Beere, Bonbon, Medizin), **Spielen**,
**Licht** (schlafen / aufwachen) und **Baden** (macht Häufchen weg). Der Ring um jeden
Knopf zeigt sein Bedürfnis. Während dein Partner schläft, werden Füttern, Spielen und Baden grau.

Tippe deinen Partner an, um seinen Namen, sein Befinden und den **Akku** zu sehen. Im Garten zeigt die obere Zeile
nur die Uhrzeit und deine Punkte; der Akku erscheint von selbst beim Laden oder unter 20 %.
Willst du die Prozentzahl immer sehen, schalte in den Optionen den Akku-Knopf (**%**) unter der Uhr ein.
(Die Ansicht NATUR zeigt den Akku immer.)

Dein Pokémon berühren: tippen zum Streicheln, hin und her streichen, doppelt tippen, damit es
hüpft, Kopf oder Bauch anstupsen, kitzeln (zu viel, und es wird sauer), ziehen, damit es
läuft, einen Kreis malen, damit es sich dreht. Neigst du das Gerät, läuft es bergab,
mit dem Bildschirm nach unten schläft es ein, und starkes Schütteln macht es schwindlig.

<table><tr><td align="center"><img src="docs/screenshots/en/tap_pet.png" width="220" alt="Partner antippen: Name, Stimmung und Akku"><br>Partner antippen: Name, Stimmung und Akku</td><td align="center"><img src="docs/screenshots/en/sleep.png" width="220" alt="Hauptbildschirm (schläft nachts)"><br>Hauptbildschirm (schläft nachts)</td><td align="center"><img src="docs/screenshots/en/card.png" width="220" alt="Pokémon-Karte"><br>Pokémon-Karte</td><td align="center"><img src="docs/screenshots/en/settings.png" width="220" alt="Optionen"><br>Optionen</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/scene_view.png" width="220" alt="Die Ansicht NATUR (Optionen)"><br>Die Ansicht NATUR (Optionen)</td><td align="center"><img src="docs/screenshots/en/stats.png" width="220" alt="Statistik"><br>Statistik</td><td align="center"><img src="docs/screenshots/en/standby.png" width="220" alt="Standby-Uhr"><br>Standby-Uhr</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/activities.png" width="220" alt="Abenteuer (nach links wischen)"><br>Abenteuer (nach links wischen)</td></tr></table>

### Pflege

- Vier Bedürfnisse von 0 bis 100: Essen, Freude, Energie und Hygiene. Sie sinken jede
  Minute im Wachzustand und viel langsamer im Schlaf. Häufchen senken die Hygiene.
- Ein Bedürfnis bei 10 oder darunter zählt als **Pflegefehler** (höchstens einer pro Stunde).
  Zwei oder mehr Häufchen, Übergewicht oder ein Bedürfnis bei 20 oder darunter können es
  **krank** machen: Gib Medizin, sonst zählen je 2 Stunden Kranksein als Fehler. Bleibt es
  10 Minuten krank und wach, nimmt es sich selbst eine Medizin aus dem Beutel.
  Es gibt nie deine Punkte aus: Ohne Medizin im Beutel bleibt es
  krank, bis du ihm eine gibst.
- Stehen alle vier Bedürfnisse eine Stunde lang auf 0, erscheint ein Weglauf-Knopf.
- **Nacht:** Ist das Licht noch an, schläft es um 23:00 von selbst ein und
  wacht um 07:00 auf. Schaltest du den Bildschirm mit PWR aus, schläft es auch, und
  nur ein weiterer Druck auf PWR schaltet ihn wieder ein: Berührungen werden dann ignoriert, damit es
  nicht in der Tasche aufwacht (hast du es mit dem Bildschirm nach unten gelegt, reicht auch
  Umdrehen).
- **Mit Akku:** Nach 5 Minuten ohne Berührung schaltet sich der Bildschirm
  von selbst aus und es schläft ein, genau als hättest du PWR gedrückt, damit seine
  Bedürfnisse kaum sinken, während du weg bist. Drücke PWR, um es zu wecken. Am Strom bleibt der
  Bildschirm an und zeigt stattdessen die Standby-Uhr.
- **Selbstpflege:** Am Strom und 10 Minuten ohne Berührung
  hebt es jedes Bedürfnis unter 40 wieder auf 50, eins pro Minute, und es wird nicht
  krank. Das passiert still: keine Animation, kein Ton, und die Standby-Uhr
  bleibt an. Das zählt nicht als deine Pflege.
- **Wesen** (beim Schlüpfen ausgelost, eine Minze aus dem Shop lost ein neues aus): Gelassen,
  Vielfraß, Verspielt, Sauber, Faul. Ein Bedürfnis sinkt etwas schneller, und seine liebste
  Pflege bringt mehr.

<table><tr><td align="center"><img src="docs/screenshots/en/care_feed.png" width="220" alt="Füttern"><br>Füttern</td><td align="center"><img src="docs/screenshots/en/care_bath.png" width="220" alt="Baden"><br>Baden</td><td align="center"><img src="docs/screenshots/en/care_pat.png" width="220" alt="Kopf streicheln"><br>Kopf streicheln</td></tr></table>

### Großwerden

- Die Entwicklung richtet sich nach dem **Alter**, für jede Linie gleich: die erste mit 3 Tagen, die
  zweite mit 5 Tagen. Jeder Pflegefehler verzögert sie um 2 Stunden, und alle Bedürfnisse müssen
  bei 40 oder mehr liegen. Wenn es so weit ist, kannst du per Knopf entwickeln oder die
  jetzige Form behalten.
- Das **Level** folgt der Entwicklung: In jeder Stufe steigt es genau dann auf das Level, bei dem
  sich die Art in den Spielen entwickelt (Bisasam 16, Bisaknosp 32), wenn die Entwicklung
  fällig ist. In der Endform oder während es auf die Entwicklung wartet, steigt es alle 4 Stunden
  um ein Level, bis 100. Level-Medaillen gibt es bei 10, 20 und 30.
- In der Endform möchte es nach **7 Tagen** auf die Farm (du kannst wählen, noch eine Weile
  zusammenzubleiben). Dann zieht es auf die **Farm**, wo du es jederzeit zurückholen kannst;
  das Album behält die Seite, und du brütest ein neues Ei aus.
- **Werte** (0-100, keine Kämpfe): Kraft (Krafttrank) bremst den Energieverlust
  um bis zu 50%, Tempo (Tempotrank) bremst den Freudeverlust um bis zu 50%, und
  Ausdauer wächst um 1 pro 3 Stunden guter Pflege (ausgeschalteter Bildschirm zählt
  tagsüber; Nachtschlaf und Licht aus pausieren sie) und senkt die Chance,
  krank zu werden, um bis zu 60%. Den Ausdauertrank kann man nicht kaufen: Er taucht im
  Gras auf dem Hauptbildschirm und bei der Schatzsuche in Spaß auf und wartet auf der
  Ernte-Seite im Beutel. Im Turnier und in den Arenen hilft jeder Wert dort, wo
  seine Werte zählen: Kraft beim Angriff, Tempo bei der Initiative, Ausdauer bei KP und
  Verteidigung.

<table><tr><td align="center"><img src="docs/screenshots/en/abilities.png" width="220" alt="Werte"><br>Werte</td><td align="center"><img src="docs/screenshots/en/medals.png" width="220" alt="Medaillen"><br>Medaillen</td></tr></table>

### Punkte und Shop

Du startest mit 10 Punkten. Die Grundpflege ist kostenlos.

- **chess.com** (sobald ein Benutzername auf der WI-FI-Seite oder in
  `CHESS_USER` eingetragen ist): einmal täglich um Mitternacht synchronisiert, beim
  nächsten Start oder mit **JETZT SYNC**. Eine Partie mit 10+ Minuten Grundzeit oder eine
  Daily-Partie bringt 10 Punkte für einen Sieg, 7 für ein Remis und 5 für eine Niederlage; Partien
  ohne Uhr (Bots) zählen nicht. Eine neue beste Rapid- oder Daily-Wertung bringt 20, jeder neue Hunderter in Rapid
  50, eine neue Bestleistung in Taktik oder Puzzle Rush 10. Der erste Sync und der erste nach
  einer Änderung des Benutzernamens merken sich nur deine aktuellen Werte.
- **Schritte** vom Beschleunigungssensor, auch bei ausgeschaltetem Bildschirm (nicht, wenn das
  Gerät per langem Druck ausgeschaltet ist): 1 Punkt pro 1000 Schritte (höchstens 5 am Tag),
  und 10 extra an dem Tag, an dem du 10.000 erreichst. Ein iPhone kann seine eigene Zahl senden
  (siehe [Schritte vom iPhone](#schritte-vom-iphone)); die höhere der beiden zählt.
- Den Pokédex einer Region vervollständigen: 200 Punkte, eine Krone und ein Shiny-Legenden-Ei
  aus dieser Region.
- Eine kleine tägliche Farm-Ernte nach 07:00.
- **Belohnungen von zu Hause**: Das iPhone eines Elternteils kann für alles Punkte geben (Hausarbeit,
  Lesen, ein guter Tag), so viele die Eltern möchten (siehe [Belohnungen vom iPhone der Eltern](#belohnungen-vom-iphone-der-eltern)).

| Artikel | Punkte |
|---|---|
| Bonbon (Freude und Essen, macht aber dick) | 2 |
| Medizin | 3 |
| Krafttrank / Tempotrank | je 5 |
| Brut-Trank (ein Ei im Garten wartet einen Tag weniger; einer pro Ei und Tag) | 20 |
| Mega-Stein (auch für Turnier-Gold, einer pro Tag) | 150 |
| Minze (gibt deinem Partner ein neues zufälliges Wesen) | 50 |
| Shinypin | 50 |
| Schiller-Bonbon (macht deinen Partner sofort shiny) | 500 |
| Normales / seltenes Ei / Legenden-Ei (1 / 3 / 7 Tage bis zum Schlüpfen) | 10 / 50 / 300 |
| Accessoires (Band, Blume, Kappe, Hexenhut, Zylinder, Krone) | 15-80 |

Tippe auf ein Ei im Beutel, um es in den Garten zu legen, bis zu drei gleichzeitig. Die Monde
daneben sind die übrigen Tage; die Tage wechseln um 07:00. Ein fertiges Ei hüpft und verdirbt
nie: Tippe darauf, damit es schlüpft. Das Baby wird dein Partner, und der alte spielt eine Weile mit
ihm und geht dann auf die Farm. (Ohne Partner und ohne jemanden auf der Farm öffnet sich ein Ei
sofort mit drei Tipps.) Beim ersten Einschalten des Geräts an jedem Tag
findest du ein normales Ei.

<table><tr><td align="center"><img src="docs/screenshots/en/yard_eggs.png" width="220" alt="Eier im Garten"><br>Eier im Garten</td><td align="center"><img src="docs/screenshots/en/hatch.png" width="220" alt="Schlüpfen"><br>Schlüpfen</td><td align="center"><img src="docs/screenshots/en/hatch_play.png" width="220" alt="Das Baby trifft den alten Partner"><br>Das Baby trifft den alten Partner</td></tr></table>

Wische im Shop nach links zum Beutel, dann zur **Ernte** (was du bei [Spaß](#spaß) bekommst), dann zu den Accessoires, dann zum Punktebuch.

Vor dem Kauf wird erst gefragt (JA / NEIN), ebenso bei allem in [Spaß](#spaß), das Punkte kostet.

Das **Punktebuch** ist die letzte Seite des Shops (oder tippe oben im Shop auf die Punkte): diese Woche
Tag für Tag, verdiente (grün) und ausgegebene (orange) Punkte, woher sie kamen (Schach, Schritte, Eishockey, Belohnungen von zu Hause, Sonstiges) und
wohin sie gingen (Shop, Spaß), und die letzte Woche. Jeden Montag zeigt der Hauptbildschirm eine kurze Zusammenfassung
der letzten Woche.

<table><tr><td align="center"><img src="docs/screenshots/en/shop.png" width="220" alt="Shop"><br>Shop</td><td align="center"><img src="docs/screenshots/en/bag.png" width="220" alt="Beutel"><br>Beutel</td><td align="center"><img src="docs/screenshots/en/accessories.png" width="220" alt="Accessoires"><br>Accessoires</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/shop_confirm.png" width="220" alt="Bestätigen vor dem Kauf"><br>Bestätigen vor dem Kauf</td><td align="center"><img src="docs/screenshots/en/points_book.png" width="220" alt="Punktebuch"><br>Punktebuch</td></tr></table>

### Überraschungen im Gras

Ab und zu raschelt ein Grasbüschel unten auf dem Hauptbildschirm: Tippe darauf, um
zu finden, was dort versteckt ist. Eins pro Tag (zwei Bonbons, eine Medizin, ein Trank oder ein
normales Ei), eins pro Woche ab Montag (ein seltenes Ei, ein Shinypin oder zwei Tränke: Ausdauer plus Kraft oder Tempo,
mit blauem Funkeln) und eins pro Monat (ein Legenden-Ei, ein Mega-Stein oder
fünf Brut-Tränke, mit goldenem Funkeln). Das wertvollste erscheint zuerst. Punkte
gibt es dabei nie.

<table><tr><td align="center"><img src="docs/screenshots/en/grass.png" width="220" alt="Ein raschelndes Grasbüschel"><br>Ein raschelndes Grasbüschel</td></tr></table>

### Reisen

Tippe auf den **Wegweiser** unten rechts im Garten, um
loszuziehen. Jeden Tag um 07:00 erreicht dein Partner einen weiteren von 201 Orten: Städte, Strände,
Wälder, Höhlen, Wüsten und verschneite Gipfel, jeder mit einem eigenen Wahrzeichen. Du besuchst nur
Orte in den Regionen, die du geöffnet hast.

- Eine Karte zeigt dir, wo du angekommen bist. Tippe auf das **Wahrzeichen**, um den Stempel des Ortes zu bekommen.
- **Kartenbuch:** Die sechste Zeile unter Abenteuer (nach links wischen) hat für jede Reiseregion eine Seite. Ein roter
  Punkt ist ein Ort mit Stempel, ein weißer Ring einer, den du besucht hast, und ein grauer Punkt einer, der noch
  kommt. Eine kleine Fahne zeigt, wo dein Begleiter heute ist, und eine Wolke verdeckt Regionen, die noch nicht
  offen sind. Tippe auf die Karte für Postkarten der Orte, die du besucht hast. Stempel sind nur zum
  Sammeln da: Sie bringen keine Punkte.
- Jeder Ort hat sein eigenes Wetter, und auch Licht, Jahreszeiten und Feiertage wechseln dort.
  (In einer Höhle regnet es nie.)
- Deine Eier, die täglichen Besucher von der Farm, Füttern, Spielen und die Post reisen mit.
- Ein Ei merkt sich, wo du es hingelegt hast: Pokémon, die zu diesem Ort passen, und in geringerem
  Maß zu seinem Wetter und seiner Tageszeit, schlüpfen eher.
- Um heimzukehren, tippe auf den Knopf mit dem **Haus**. Das dauert einen Tag: Das Gerät fragt erst, und du
  bist am nächsten Morgen um 07:00 zu Hause. Bis dahin kannst du es dir anders überlegen.

Die Karten sind eigene Pixelkunst und liegen auf der [SD-Karte](#sd-karte). Die ersten 76 sind zusätzlich
im Gerät selbst gespeichert. Diese Orte erreichst du also auch, wenn die Reisekarten auf der SD-Karte fehlen.
Die letzte Zeile in den Optionen zeigt dir, ob alle auf der SD-Karte sind: **Reisekarten 6/6**. Fehlt eine Datei oder ist sie veraltet, steht in dieser Zeile ihr Name:
Kopiere die Reisekarten dann noch einmal auf die SD-Karte, wie unter [SD-Karte](#sd-karte) erklärt.

<table><tr><td align="center"><img src="docs/screenshots/en/travel_arrive.png" width="220" alt="Ankunft an einem neuen Ort"><br>Ankunft an einem neuen Ort</td><td align="center"><img src="docs/screenshots/en/travel_map.png" width="220" alt="Eine Reisekarte und ihr Wahrzeichen"><br>Eine Reisekarte und ihr Wahrzeichen</td></tr><tr><td align="center"><img src="docs/screenshots/en/map_book.png" width="220" alt="Kartenbuch"><br>Kartenbuch</td><td align="center"><img src="docs/screenshots/en/postcard.png" width="220" alt="Eine Postkarte mit ihrem Stempel"><br>Eine Postkarte mit ihrem Stempel</td></tr></table>

### Pokédex, Farm und Album

- Die 9 Regionen öffnen sich der Reihe nach: Die nächste öffnet sich, sobald alle häufigen
  und seltenen Arten der vorherigen registriert sind. Eier bringen nur Arten
  aus offenen Regionen. Ist auf der Wi-Fi-Seite **Leichte Regionen** angehakt, öffnen schon 10
  beliebige registrierte Arten einer Region die nächste. Wird es später ausgeschaltet,
  bleiben bereits offene Regionen offen.
- Die **Farm** bewahrt Begleiter, die du dorthin schickst, auf der SD-Karte auf. Sie wachsen
  langsam weiter (mit einem Drittel des Tempos, bis sie alt genug für die Entwicklung sind,
  danach mit einem Zehntel, und ohne sich zu entwickeln). Sie kommen gesund zurück und
  laufen manchmal über den Hauptbildschirm. Arten auf der Farm kommen nicht aus
  Eiern oder Entwicklungen. Die Farm hält von jeder Art nur eins: Ist schon eins
  dort, kann kein weiteres derselben Art hinein (du kannst es stattdessen freilassen).
  Tippe auf das Herz auf der Seite eines Farm-Pokémon, um es zum Favoriten zu machen: Favoriten
  kommen auf der Farm-Seite zuerst (der Rest folgt in Pokédex-Reihenfolge) und wenn du
  Pokémon für die Arenen und Spaß auswählst.
- **Freunde zu Hause:** Im Garten leisten drei Farm-Pokémon
  abwechselnd deinem Begleiter Gesellschaft. Sie werden jeden Tag um 07:00 ausgewählt.
  Zusammen spielen sie, teilen Beeren und ziehen Gemüse, einen Schritt pro Tag. Ab und
  zu zanken sie sich, vertragen sich aber immer innerhalb einer Minute, schneller, wenn du
  auf die Regenwolke tippst oder beide streichelst. Wenn sie sich schon ein wenig kennen und du dreimal hintereinander dasselbe Pokémon streichelst, kann
  das andere eifersüchtig werden: Streichle es dann auch. Je mehr Zeit sie zusammen verbringen, desto besser
  werden sie befreundet: Tippe auf den Besuch, um seine Herzen zu sehen. Gute Freunde stehen näher, essen
  zusammen und schlafen Seite an Seite. Freundschaften werden auf der SD-Karte gespeichert.
- Das **Album** hat eine Seite für jeden Begleiter, der gegangen ist, mit Daten, Level,
  Medaillen und wie es endete.
- Einmal am Tag wird ein **Backup** des Spiels auf die SD geschrieben (Wi-Fi-Daten sind
  nicht dabei). Öffne in den Optionen **BACKUP** und tippe auf **SPEICHERN**, um eine
  neue Kopie zu sichern. **LADEN** setzt das Spiel auf dieses Backup zurück, samt Begleiter.
  Beide Tasten fragen vorher nach. Ist dein aktueller Begleiter nicht der aus dem Backup
  (eine andere Art oder ein anderes Pokémon derselben Art) und hat die Farm keins
  seiner Art, geht er zuerst auf die Farm, damit du ihn behältst.
- **Umzug auf ein anderes Gerät:** Tippe auf dem alten Gerät auf **SPEICHERN**. Flashe das neue
  Gerät und stecke dann die SD-Karte des alten hinein (sie enthält auch die Farm, das Album
  und die Freundesfotos). Hat die Karte ein Backup, zeigt der Starter-Bildschirm
  **LADEN** mit seinem Datum. Tippe darauf und bestätige, ohne einen Starter zu wählen.
  Richte dann das Wi-Fi ein, damit die Uhr stimmt. Wenn auf dem neuen Gerät alles passt,
  lösche das alte mit dem Web-Installer, damit sich nicht zwei Geräte ein Spiel teilen.

<table><tr><td align="center"><img src="docs/screenshots/en/dex_cover.png" width="220" alt="Titelseite der Region"><br>Titelseite der Region</td><td align="center"><img src="docs/screenshots/en/dex_locked.png" width="220" alt="Gesperrte Region"><br>Gesperrte Region</td><td align="center"><img src="docs/screenshots/en/dex_grid.png" width="220" alt="Übersicht der Region"><br>Übersicht der Region</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/dex_detail.png" width="220" alt="Pokédex-Eintrag"><br>Pokédex-Eintrag</td><td align="center"><img src="docs/screenshots/en/farm.png" width="220" alt="Farm"><br>Farm</td><td align="center"><img src="docs/screenshots/en/album.png" width="220" alt="Album"><br>Album</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_garden.png" width="220" alt="Freunde zu Hause: im Garten"><br>Freunde zu Hause: im Garten</td></tr></table>

### Turnier

Wische auf dem Hauptbildschirm nach links, tippe auf **Turnier** und wähle eine der elf Disziplinen. Dein
Begleiter tritt gegen zwei zufällig gezogene Pokémon an, jeweils am eigenen
Austragungsort der Disziplin. Niemand tippt und niemand kämpft: Alles läuft von allein ab.

Wer gut abschneidet, hängt davon ab, was jedes Pokémon ausmacht: die Werte seiner Art (jede Disziplin
gewichtet sie auf ihre Weise), seine Gene und sein Training, seine Entwicklungsstufe,
Mega-Entwicklung (+15%) und sein Typ. Rivalen bekommen zufällige Gene und Training, und jede
Disziplin hat etwas Glück dabei, daher gewinnt nicht immer der Stärkste.

| Disziplin | Was zählt | Typ-Bonus | Ort |
|---|---|---|---|
| 100m-Lauf | Tempo | Elektro +15%, Kampf +10% (Gestein, Stahl -10%) | Laufbahn mit Tribünen |
| Hürden | Tempo und Sprungkraft | Kampf +15%, Käfer +10% (Gestein, Stahl -10%) | Bahn mit Hürden |
| 50m Kraul | Tempo und Ausdauer | Wasser +25%, Eis +10% (Feuer, Gestein -15%) | Becken mit Bahnleinen |
| Weitsprung | Kraft und Tempo | Kampf, Flug +15% (Gestein, Stahl -10%) | Anlauf, Brett und Sandgrube |
| Hochsprung | Kraft | Flug +25%, Psycho +15% (Gestein, Stahl -15%) | Latte und Matte |
| Gewichte | Kraft und Standfestigkeit | Kampf +20%, Stahl, Gestein +15% (Flug, Fee, Käfer -10%) | Bühne mit Scheinwerfern |
| Klettern | Kraft und Tempo | Gestein +20%, Boden +15%, Käfer +10% (Wasser, Stahl -10%) | Kletterwand |
| Tauchen | Technik | Wasser +20%, Psycho, Flug, Fee +10% (Feuer, Gestein -15%) | Sprungturm und Becken |
| Eislauf | Tempo | Eis +25%, Fee +10% (Feuer -15%) | Eisbahn |
| Fackellauf | Ausdauer | Feuer +25%, Drache +10% (Wasser, Eis -10%) | Straße in der Stadt |
| Crosslauf | von allem etwas | Unlicht, Geist +15%, Gift, Pflanze +10% (Stahl, Gestein -10%) | Waldweg mit Baumstämmen |

Eine Goldmedaille macht deinen Begleiter froh, und die erste jedes Tages bringt einen **Mega-Stein**.
Antreten macht ein wenig müde. Schlafend, krank oder sehr müde kann er nicht teilnehmen.

<table><tr><td align="center"><img src="docs/screenshots/en/tournament_menu.png" width="220" alt="Turnier"><br>Turnier</td><td align="center"><img src="docs/screenshots/en/tournament_race.png" width="220" alt="Fackellauf"><br>Fackellauf</td><td align="center"><img src="docs/screenshots/en/tournament_podium.png" width="220" alt="Siegerpodest"><br>Siegerpodest</td></tr></table>

### Arenen

Wische auf dem Hauptbildschirm nach links und tippe auf **Arenen**. Jede Region hat 8 Arenen (72
insgesamt) mit den Arenaleitern und Orden aus den Spielen und je drei Pokémon, die der Arenaleiter
im Anime eingesetzt hat. Es bleibt Sport, keine Kämpfe: Jede Arena wählt die drei
Disziplinen, die am besten zu ihrem Typ passen, und es ist ein Teamwettkampf 3 gegen 3.

- Dein Team ist dein Begleiter plus zwei Pokémon, die du von der Farm wählst (dort brauchst du
  mindestens zwei). Vor dem Start kannst du tauschen, wer welche Disziplin macht. Der
  Arenaleiter setzt jedes seiner Pokémon dort ein, wo es am stärksten ist.
- Jede Disziplin ist eins gegen eins: Gewinne zwei von drei, und der Orden gehört dir.
- Arenen öffnen sich mit ihrer Region und kommen der Reihe nach: Du brauchst den Orden der
  vorherigen. Ein Versuch pro Arena und Tag.
- Jede Arena ist schwerer als die vorige: Die Pokémon der Arenaleiter haben bessere Gene und
  mehr Training. Ein paar Teams, die in ihren eigenen Disziplinen viel zu stark waren (etwa das von Delion),
  wurden abgeschwächt, damit eine gut aufgezogene Farm jede Liga gewinnen kann.
- Orden 2, 4 und 6 einer Region bringen außerdem ein seltenes Ei, Orden 8 ein legendäres Ei.
- Mit allen 8 Orden öffnet sich die **Liga** der Region: die Top Vier und dann der
  Champ, einer nach dem anderen (ein Versuch pro Tag). Der erste Sieg bringt ein
  legendäres Ei und einen Shinypin.

Die Arenaliste ist auch die Ordensbox: Wische nach links/rechts, um die Region zu wechseln.

<table><tr><td align="center"><img src="docs/screenshots/en/gyms_list.png" width="220" alt="Arenen und Orden"><br>Arenen und Orden</td><td align="center"><img src="docs/screenshots/en/gyms_detail.png" width="220" alt="Eine Arena"><br>Eine Arena</td><td align="center"><img src="docs/screenshots/en/gyms_lineup.png" width="220" alt="Team"><br>Team</td></tr></table>

### Spaß

Wische auf dem Hauptbildschirm nach links und tippe auf **SPASS**. Es gibt vier Aktivitäten,
und jeder Typ hat eine. Dein Partner geht mit, wenn er den passenden Typ hat (wach, gesund
und nicht zu müde). Sonst wählst du ein Pokémon mit passendem Typ von der Farm. Verschiedene
Typen zu sammeln lohnt sich also.

| Aktivität | Typen | Kosten | So geht's | Was du bekommst |
|---|---|---|---|---|
| Obstgarten | Pflanze, Käfer, Boden, Gift, Fee | 8 pro Beet | 3 Beete in Echtzeit: pflanzen, einmal gießen (reif in 12 h, ohne Gießen in 24 h), ernten | 2-3 Früchte |
| Angeln | Wasser, Eis, Drache | 5 | auswerfen, dann tippen, wenn der Schwimmer abtaucht | Fische, Perlen, ab und zu ein Wasser-Ei |
| Mine | Gestein, Stahl, Kampf, Feuer | 10 | auf den Stein tippen, bis er zerbricht | Mega-Splitter (10 ergeben einen Mega-Stein), manchmal ein Fossil-Ei |
| Schatzsuche | Normal, Flug, Elektro, Psycho, Geist, Unlicht | 8 | es zieht für eine Stunde los, dann holst du es ab | Bonbons, Medizin, Tränke, ein Accessoire, selten ein Shinypin |

SPASS **kostet Punkte und bringt nie welche**: Punkte gibt es weiterhin vom Schach. Schach
bringt am selben Tag auch Glück: Wenn du gespielt hast, gibt es bei jeder Aktivität eine
Sache mehr. Wenn du gewonnen hast, sind seltene Funde doppelt so wahrscheinlich.

- **Früchte** steigern das Training: KRAFTFRUCHT, AUSD.FRUCHT und TEMPOFRUCHT
  je +3, die GOLDFRUCHT +3 auf alle drei Werte und volle Freude. Bis zu 3 pro Tag und
  Pokémon steigern etwas (danach sind sie nur ein Snack). Training hilft im
  Turnier und in den Arenen. Auch Farm-Pokémon können Früchte essen (tippe oben auf
  ihrer Seite in der Farm auf eine), denn Arena-Partner nutzen ihr eigenes Training.
- **Fisch** macht satt, eine **Perle** macht es sehr froh. Fische und Früchte gibt es auch im
  Menü **Füttern** (in einer zweiten Reihe, wenn du welche hast).
- Während dein Partner auf Schatzsuche ist, zeigt der Hauptbildschirm ein Schild
  mit den restlichen Minuten.

<table><tr><td align="center"><img src="docs/screenshots/en/fun_list.png" width="220" alt="SPASS"><br>SPASS</td><td align="center"><img src="docs/screenshots/en/fun_orchard.png" width="220" alt="OBSTGARTEN"><br>OBSTGARTEN</td><td align="center"><img src="docs/screenshots/en/fun_fishing.png" width="220" alt="ANGELN"><br>ANGELN</td></tr></table>

### Freunde: Treffen und Post

Wenn ein Freund auch ein Gerät hat, können die beiden Freunde werden. Wische auf dem Hauptbildschirm nach links und tippe auf **FREUNDE**: **TREFFEN** steht
oben, darunter stehen deine Freunde. Beide Geräte brauchen diese Firmware oder neuer.

**Treffen (Geräte nebeneinander)**: Beide öffnen **TREFFEN**, und jedes Gerät findet das andere, wenn sie nah beieinander sind.
Tippe auf das andere Gerät und sagt auf beiden Ja; beide Bildschirme zeigen denselben 4-stelligen Code, und wenn er übereinstimmt, seid ihr
Freunde. Solange die Seite offen ist, funken die Geräte direkt miteinander (ESP-NOW) und das WLAN zu Hause pausiert; es
kommt zurück, wenn die Seite geschlossen wird oder nach 3 Minuten ohne Aktivität.

**Namen**: Deine Freunde sehen dich unter dem Namen auf dem weißen Schild oben auf der Seite **FREUNDE**. Tippe
darauf, um einen eigenen Namen zu wählen, mit bis zu 11 Buchstaben. Deine Freunde bekommen ihn beim nächsten
Treffen oder Sync, sobald auch ihr Gerät eine Version mit dieser Funktion hat. Zwei Freunde heißen gleich? Öffne
einen davon und tippe oben auf den Namen, um ihm einen Spitznamen zu geben; nur dein Gerät zeigt ihn an. Um zum
ursprünglichen Namen zurückzukehren, leere das Feld und tippe auf **OK**.

Mit einem Freund in der Nähe:

- **Spielen**: Die beiden Pokémon rennen, fangen und tanzen zusammen; wenn beide Kinder gleichzeitig ihr eigenes Pokémon antippen, klatschen sie ab.
- **Paket**: Wähle etwas aus dem Beutel; es geht nur weg, wenn der Freund es annimmt, sonst kommt es zurück.
- **Tauschen**: Jedes Kind wählt ein Pokémon von seiner Farm, beide sehen das Paar, und wenn beide Ja sagen, wird getauscht. Nur Farm-Pokémon (nie der Partner), zwei verschiedene Arten und nie eine Art, die das andere Gerät schon hat: auf seiner Farm, als Partner, im Ei oder gerade auswärts zu Besuch (dann heißt es „<Freund> hat es schon“). Pokémon auf Schatzsuche sind ausgegraut. Eine verlorene Nachricht oder ein Freund, der weggeht, kostet nie ein Pokémon: Schlimmstenfalls behalten beide eine Kopie.
- **Rennen und Arenen zusammen**: Ein Turnierrennen mit einem dritten, zufälligen Gegner; in der Arena bringt der Einladende zwei mit und der Partner des Freundes ist der dritte. Gewinnt ihr zusammen, bekommen beide Geräte ein Teamgeschenk (ein Ei, bis zu 3 am Tag; wenn dort noch keiner von beiden gewonnen hatte, ein seltenes Ei oder in der Liga ein legendäres, dazu eine Goldfrucht), und jedes Gerät bekommt auch den Orden, wenn diese Arena dort offen ist. Bei Gleichstand teilt man sich einen Platz auf dem Podest, damit beide Geräte dieselbe Reihenfolge zeigen.
- **Foto**: Eins pro Freund und Tag, beim ersten Treffen, gespeichert auf der SD-Karte und auf der Freundesseite zu sehen. Der Pokédex markiert auch Arten, die ein Freund großgezogen hat (sie zählen nicht als von dir großgezogen).

**Post (wenn ihr getrennt seid)**: Nach einem Treffen kennen beide Geräte das Postfach des anderen. In der **FREUNDE**-Liste steht bei
einem Freund, dem du schreiben kannst, „Besuch, Karte, Paket“; steht dort „Erst einmal treffen“ (zum Beispiel bei einem Freund von
vor der Post-Funktion), braucht es zuerst noch ein **TREFFEN**. Tippe auf den Freund und wähle:

- **BESUCH**: Dein Partner geht auf seinen Bildschirm. Sein Gerät zeigt, wessen Pokémon zu Besuch gekommen ist, und dein
  Partner bleibt dort 3 Minuten. Du brauchst einen Partner (kein Ei) und kannst jeden Freund bis zu 3-mal am Tag besuchen.
- **POSTKARTE**: Wähle einen Boten (deinen Partner oder ein beliebiges Pokémon von deiner Farm; er bringt nur die Karte und
  verlässt deine Farm nicht), dann einen von 12 Sätzen und eines von 8 Bildern. Die Sätze: Hallo! · Fehlst mir! ·
  Spielen wir! · Bis morgen! · Guten Morgen! · Träum schön! · Danke schön! · Du schaffst das! · Frohen
  Geburtstag! · Toller Tag heute! · Heute Schach gewonnen! · Entwicklung geschafft!
- **PAKET**: Wähle einen Boten, dann einen Gegenstand aus dem Beutel. Er verlässt deinen Beutel beim Absenden.
- **Einladen**: Lade das Pokémon des Freundes für einen ganzen Tag, zum Übernachten oder für einen Arbeitstag zu dir ein (siehe unten).
- **STIMME**: Halte die Taste gedrückt und sprich, bis zu 10 Sekunden lang. Beim Loslassen hörst du die Aufnahme: Tippe auf **Senden** oder auf **Nochmal**, um sie neu aufzunehmen. Ein Bote bringt sie wie eine Postkarte. Diese Zeile erscheint nur, wenn das Gerät deines Freundes Version 2026.12.25 oder neuer und ein eigenes Postfach hat (siehe unten): Das kostenlose ntfy.sh ist für Sprachnachrichten zu klein. Beide Geräte brauchen eine microSD-Karte.

Das Gerät fragt nach, bevor etwas losgeht, und zeigt dann „Gesendet! Kommt beim nächsten Sync“. Beide Geräte brauchen WLAN. Post
geht beim nächsten Sync raus und kommt dann an: alle 15 Minuten am USB, mit dem Wetter im Akkubetrieb, oder früher mit
**JETZT SYNC** unten auf der Freundesseite. Die Zeile des Freundes zeigt, wie viele Postkarten und Pakete
noch unterwegs sind; warten zu viele, bittet dich das Gerät, kurz zu warten.

Auf dem Gerät des Freundes läuft der Bote auf den Hauptbildschirm und wartet mit einem Briefumschlag oder einem Paket, bis
jemand ihn antippt („Tippen: öffnen“). Er zeigt die Postkarte oder das Geschenk, bleibt 3 Minuten und geht wieder; ein Geschenk kommt
in den Beutel. Postkarten und Geschenke werden alle 4 Stunden neu gesendet, bis das Gerät des Freundes sie bestätigt; ein Besuch wird
nur einmal gesendet. Ein Geschenk, das nicht innerhalb von 14 Tagen bestätigt wird, kommt zurück in deinen Beutel („Ein Geschenk ist zurück
im Beutel“). Du kannst bis zu 4 Freunde haben. Treffen und Post **bringen keine Punkte**.

**Einladen (ein längerer Aufenthalt)**: Tippe auf der Seite des Freundes auf **Einladen** und wähle einen von drei Aufenthalten. Jeder
kann nur zu bestimmten Uhrzeiten geschickt werden (sonst steht dort „Ab 7 Uhr“), und sein Knopf zeigt, wann der Gast
nach Hause ginge. Zeiten werden auf die nächste volle Stunde aufgerundet.

| Aufenthalt | Einladen zwischen | Der Freund antwortet bis | Geht nach Hause |
| --- | --- | --- | --- |
| Ein ganzer Tag | 7:00 und 20:00 | 12 Stunden später | 24 Stunden nach dem Ja |
| Übernachten | 12:00 und 21:30 | 22:00 | 9:00 am nächsten Morgen |
| Ein Arbeitstag | 6:00 und 14:00 | 15:00 | 17:00, oder 2 Stunden nach dem Ja, falls das später ist |

Die Einladung reist wie eine Postkarte. Auf dem Gerät des Freundes bringt ein Bote sie („<Freund> lädt dein
Pokémon ein!“); dort tippt man auf **Auswählen** und wählt, wer geht (den Partner oder ein Farm-Pokémon), oder auf **Nächstes Mal**.
Pokémon auf Schatzsuche können nicht gehen. Geht der Partner, fragt das Gerät nach einem neuen (**Neuen Partner
wählen**), also braucht die Farm ein weiteres Pokémon, das seinen Platz einnimmt. Solange es weg ist, bleibt es auf seiner eigenen Farm
(Antippen zeigt „<Pokémon> ist bei <Freund>“) und kann nicht getauscht werden. Wenn der Aufenthalt endet, kommt es heim auf die
Farm, läuft auf den Hauptbildschirm und sagt „Bin wieder da!“ und was es erlebt hat.

Bei dir kommt der Gast beim nächsten Sync an („Von <Freund> kommt <Pokémon> zu Besuch!“) und spaziert mit deinem Partner über den
Hauptbildschirm. Tippe ihn an, um zusammen zu spielen: an einem ganzen Tag ein Ballspiel (tippe auf den Ball, um ihn zu schießen),
am Arbeitstag eine Mauer bauen (tippe auf den Steinhaufen) und beim Übernachten ab 19:00 zwei kleine Betten mit einer
Lampe (tippe auf die Lampe); früher am Tag spielen sie Ball, und immer wenn dein Partner schläft, gehen sie auch
ins Bett. Mit einem Gast zu spielen muntert deinen Partner einmal am Tag auf, bringt aber keine Punkte. Wenn die Zeit um ist, sagt er
„Tschüss!“ und geht nach Hause, und auf seinem eigenen Gerät erzählt er, wie es war: die geschossenen Tore, die gelegten Steine oder die
kleinen Betten.

Immer nur eine Einladung: keine, solange eine auf Antwort wartet oder ein Gast da ist, und 24 Stunden zwischen
zwei Einladungen. Sagt der Freund **Nächstes Mal** oder antwortet nicht rechtzeitig, kannst du sofort wieder einladen. Zum
Einladen brauchst du einen Partner (kein Ei, nicht auf Schatzsuche). Nichts wechselt den Besitzer: Der Gast ist nur
zu Besuch und geht immer heim auf seine eigene Farm. Beide Geräte brauchen diese Firmware (2026.12.04 oder neuer).

Post läuft über ein Internet-Postfach, standardmäßig [ntfy.sh](https://ntfy.sh) (kostenlos, ohne Konto). Alles ist
verschlüsselt und signiert mit dem Schlüssel, der beim Koppeln der beiden Geräte entstand, also sieht das Postfach nur Rauschen. Für ein
eigenes Postfach richte den kostenlosen Cloudflare Worker in [`tools/mailbox-worker`](tools/mailbox-worker/README.md) ein und
setze `MAILBOX_URL` und `MAILBOX_KEY` in `config_private.h`. Freunde gehören zum Spielstand, nicht zum Gerät: Bringst du einen
Spielstand auf ein anderes Gerät, kennen deine Freunde ihn weiterhin.

<table><tr><td align="center"><img src="docs/screenshots/en/friends.png" width="220" alt="Freunde"><br>Freunde</td><td align="center"><img src="docs/screenshots/en/friends_meet.png" width="220" alt="Treffen"><br>Treffen</td><td align="center"><img src="docs/screenshots/en/friends_menu.png" width="220" alt="Ein Freund in der Nähe"><br>Ein Freund in der Nähe</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_play.png" width="220" alt="Zusammen spielen"><br>Zusammen spielen</td><td align="center"><img src="docs/screenshots/en/friends_mail.png" width="220" alt="Ein Bote kommt"><br>Ein Bote kommt</td><td align="center"><img src="docs/screenshots/en/friends_card.png" width="220" alt="Postkarte"><br>Postkarte</td></tr></table>

### Mega-Entwicklung

Nutze einen **Mega-Stein** aus dem Beutel: Die 41 Arten mit Mega-Sprites in PMD
SpriteCollab (Glurak X, Mewtu Y, Gengar, Lucario, Rayquaza...) werden für
24 Stunden zur Mega-Form und verwandeln sich danach zurück. Sie bleiben Mega auf der Farm und wenn du
sie von dort für dein Arena-Team auswählst. Hat dein Partner keine Mega-Form, ist der Stein
im Beutel ausgegraut und lässt sich nicht antippen. Die Sprites liegen als `mons/mNNN.bin` auf der SD (`tools/pack_pmd.py mega`).
Manche Megas aus den Spielen, wie Turtok oder Glurak Y, fehlen noch, weil
es keine Sprites für sie gibt; die Anleitung auf der Website listet die vorhandenen auf.

### Schritte vom iPhone

Das Gerät kann die Schritte des Tages aus der Health-App des iPhones übernehmen (praktisch, wenn das
Gerät zu Hause bleibt). Es muss im WLAN zu Hause sein, am Strom hängen oder im Akkubetrieb wach sein
(Bildschirm an: erst PWR drücken; sobald sich der Bildschirm von selbst ausschaltet, geht es offline, um den
Akku zu schonen); das Handy im selben Netzwerk. Der Code steht auf der Statistikseite (OPTIONEN → Statistik →
„Handy-Schrittcode“).

In der App **Shortcuts**: Automation → New Automation → **Time of Day** (zum
Beispiel 9:00 PM, täglich) → Run Immediately, mit diesen Aktionen:

1. **Find Health Samples**, bei denen Typ **Steps** und Startdatum **Today** ist.
2. **Calculate Statistics**: **Sum** der Health Samples.
3. **Get Contents of URL**: `http://tamapoke.local/steps?n=` + die Summe + `&k=` + dein Code.

Beim ersten Mal fragt iOS nach Zugriff auf das lokale Netzwerk: bitte erlauben. Gesundheitsdaten sind
gesperrt, solange das Handy gesperrt ist; wähle also eine Uhrzeit, zu der es meist benutzt wird (oder
starte den Kurzbefehl von Hand). Das Gerät behält den höheren Wert aus Handy und
eigener Zählung, so wird nichts doppelt gezählt.

### Eishockey-Training vom iPhone

Ein zweiter Kurzbefehl schickt Minuten Eishockey-Training (auf einem SuperDeker oder mit etwas
anderem): **1 Punkt pro 5 Minuten, bis zu 6 am Tag**. Mehrere Einheiten am Tag zählen zusammen,
der Hauptbildschirm zeigt die heutigen Minuten und Punkte, und das Punktebuch hat eine
Zeile „Hockey“. Lass ihn auf dem Handy eines Elternteils, damit die Punkte ehrlich bleiben.

In der App **Shortcuts** ein neuer Kurzbefehl mit:

1. **Ask for Input**: Typ **Number**, Frage „Wie viele Minuten Eishockey-Training?“.
2. **Get Contents of URL**: `http://tamapoke.local/hockey?min=` + Provided Input + `&k=` + dein Code (derselbe wie für die Schritte).
3. **Show Result** (optional): Das Gerät antwortet `{"ok":true,"min":15}`.

Gleiche Bedingungen wie bei den Schritten: Gerät am Strom oder wach, Handy im WLAN zu Hause.

### Belohnungen vom iPhone der Eltern

Mit einem dritten Kurzbefehl können Eltern Punkte für alles Mögliche geben (Hausarbeit, Lesen,
ein schöner Tag): **0 bis 100 Punkte pro Mal, ohne Tageslimit**. Das Gerät wacht auf und
zeigt „BELOHNUNG“ mit den Punkten, und das Punktebuch hat eine Zeile „Belohnung“. Lass ihn auf
dem Handy eines Elternteils.

In der App **Shortcuts** ein neuer Kurzbefehl mit:

1. **Ask for Input**: Typ **Number**, Frage „Wie viele Punkte? (1-10)“.
2. **Get Contents of URL**: `http://tamapoke.local/reward?pts=` + Provided Input + `&k=` + dein Code (derselbe wie für die Schritte).
3. **Show Result** (optional): Das Gerät antwortet `{"ok":true,"pts":5}`.

Gleiche Bedingungen wie bei den Schritten: Gerät am Strom oder wach, Handy im selben WLAN wie das Gerät.

### Spielzeit-Timer für Eltern

Eltern können festlegen, wie lange gespielt wird und wie lange das Gerät danach Pause macht. Wische nach unten zu den
Optionen und tippe auf das **Vorhängeschloss**:

1. Beim ersten Mal wählst du einen 4-stelligen Elterncode und gibst ihn zweimal ein. Der Handy-Schrittcode geht dafür nicht, denn den können Kinder auf der Statistikseite sehen.
2. Wähle **Spielen** (bis zu 4 Stunden oder **Sofort Pause**) und **Pause** (von 5 Minuten bis 12 Stunden) und tippe dann auf **START**.

Das Gerät sagt Bescheid, wenn noch 5 Minuten und noch 1 Minute übrig sind. Dann sperrt es sich: Der Bildschirm zeigt deinen
Partner schlafend und wie lange es dauert, bis du wieder spielen kannst. Nur das Vorhängeschloss unten funktioniert noch,
um die Pause mit dem Code früher zu beenden. Dein Partner wird in der Zwischenzeit versorgt. Wenn gerade ein Tausch,
eine Arenarunde mit einem Freund oder etwas anderes läuft, wartet die Pause bis zu 3 Minuten, bis es fertig ist.

Ein Neustart des Geräts oder eine verstellte Uhr verkürzt die Pause nicht. Nach 5 falschen Codes hintereinander
musst du eine Minute warten.

Es geht auch vom Handy aus, sobald der Code auf dem Gerät festgelegt ist (gleiche Bedingungen wie bei den Schritten):

- `http://tamapoke.local/timer?play=30&rest=60&k=` + der Elterncode: 30 Minuten spielen, dann 60 Minuten Pause. `play=0` startet die Pause sofort.
- `http://tamapoke.local/timer?off=1&k=` + der Elterncode: schaltet den Timer aus.

Code vergessen? Schließ das Gerät an einen Computer an, öffne eine serielle Konsole mit 115200 Baud und sende
`TIMER CLEAR`. Das löscht den Timer und den Code; dein Spielstand bleibt erhalten.

<table><tr><td align="center"><img src="docs/screenshots/en/play_timer.png" width="220" alt="Spielzeit"><br>Spielzeit</td><td align="center"><img src="docs/screenshots/en/rest_time.png" width="220" alt="Ruhezeit"><br>Ruhezeit</td></tr></table>

### Welt und Strom

- Wetter von Open-Meteo: stündlich am Strom, alle 3 Stunden im Akkubetrieb
  (nicht zwischen 00:00 und 06:00). Regen, Schnee, Nebel und Gewitter erscheinen auf dem Bildschirm und
  beeinflussen die Laune je nach Typ; Sonnenauf- und -untergang bestimmen Tag und Nacht.
- Jahreszeiten, Feiertage (Neujahr, Mondneujahr, Laternenfest, Valentinstag,
  Ostern, Mutter- und Vatertag, Drachenbootfest, Kanadatag, Mondfest,
  Erntedankfest, Halloween, Weihnachten) und ein Geburtstag (über die serielle Konsole mit
  `BDAY month day` eingestellt).
- **Standby-Uhr:** Am Strom und 90 Sekunden unberührt, zeigt der Bildschirm
  eine große Uhr mit Datum und Wetter.
- Die Uhrzeit kommt beim Start und jede Stunde per NTP.

<table><tr><td align="center"><img src="docs/screenshots/en/scene_snow_night.png" width="220" alt="Verschneite Nacht"><br>Verschneite Nacht</td><td align="center"><img src="docs/screenshots/en/scene_christmas.png" width="220" alt="Weihnachten"><br>Weihnachten</td><td align="center"><img src="docs/screenshots/en/scene_halloween.png" width="220" alt="Halloween"><br>Halloween</td></tr></table>

### Stack-chan / xiaozhi (optional)

Das Gerät spricht nicht direkt mit dem Roboter oder dem Sprachmodell: Ein
Stack-chan (oder ein anderes xiaozhi-Gerät) läuft über den xiaozhi-Sprachdienst,
und xiaozhi gibt jedem Agenten einen MCP-Endpunkt, mit dem sich externe Tools verbinden können. Kopiere
ihn von der MCP-Seite der Assistenten-App (er sieht so aus:
`wss://api.xiaozhi.me/mcp/?token=...`) in **Stack-chan-Sprachsteuerung** auf der
WI-FI-Seite. Welches Modell der Agent nutzt (Qwen, DeepSeek...), spielt keine Rolle.

Mit gespeichertem Endpunkt und USB-Strom bleibt das Gerät als
MCP-Server online. Ein xiaozhi-Agent (zum Beispiel auf einem Stack-chan) kann dann den
Zustand des Haustiers abfragen und es füttern, mit ihm spielen, es baden, ins Bett bringen oder wecken,
Bonbons oder Medizin geben, Schachpunkte und Pokédex-Fortschritt melden, günstige
Items kaufen und die Farm auflisten.

## Für Entwickler

```bash
./test/run_tests.sh            # host tests (C++)
python3 test/test_tools.py     # sketch and tool checks
python3 tools/test_i18n_formats.py
```

- Chinesische, japanische und koreanische Schrift: `tools/make_zh_font.py` erstellt `zhfont.h`
  aus den WenQuanYi-BDF-Dateien im U8g2-Repository (`tools/font/bdf`), mit
  nur den Zeichen, die wirklich angezeigt werden. Nach neuem chinesischem,
  japanischem oder koreanischem Text erneut ausführen.
- Russische Schrift: `tools/make_cyr_font.py` erstellt `cyrfont.h` aus der kyrillischen
  5x8-Schrift der U8g2-Arduino-Bibliothek (`src/clib/u8g2_fonts.c`), mit einem
  quadratischen Punkt statt des kreuzförmigen.
- Regionsbilder: `tools/make_regions.py` erstellt `regions.h` und die `bgN.bin`-
  Hintergründe aus `tools/assets/regions_source.png`.
- Pokédex-Daten: aus PokéAPI generiert (`tools/gen_dex*.py`).
- Serielle Konsole mit 115200 Baud zum Debuggen, zum Beispiel `HEALTH`, `STATS`,
  `SHOT` (Bildschirmabzug), `WX`, `SYNC`.
- Vor dem Veröffentlichen durchsucht `tools/privacy_check.py` alles, was hochgeladen würde, nach
  den Werten in `config_private.h` und einer optionalen lokalen `.privacy_denylist`.
  Es kann als `pre-push`-Hook laufen.
- Website: `website/` ist eine statische Next.js-Seite (`npm ci && npm run build`, Ausgabe
  in `website/out`). Der Website-Workflow veröffentlicht sie zusammen mit dem Installer (`web/`) auf GitHub Pages. Ihr Turnier nutzt eine Portierung von `sport.h`: Nach
  Änderungen an `sport.h` mit `bash website/scripts/check-sport.sh` beide vergleichen.
- CI läuft nicht bei Änderungen, die nur `website/`, `web/`, `docs/` oder
  Markdown-Dateien betreffen.

## Danksagungen

- Ursprüngliches Projekt: [socquique/TamaPoke](https://github.com/socquique/TamaPoke)
  von Quique Tortosa und Mitwirkenden.
- Sprites: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
  (CC BY-NC 4.0; Credits pro Sprite in dessen `tracker.json`).
- Artdaten und Namen: [PokéAPI](https://pokeapi.co).
- Chinesische, japanische und koreanische Schrift: WenQuanYi Bitmap Song, aus dem
  [U8g2](https://github.com/olikraus/u8g2)-Repository.
- Russische Schrift: X11 misc-fixed 5x8 (gemeinfrei), aus U8g2.
- Ordennamen in anderen Sprachen: WikiDex, Poképédia, PokéWiki, Pokémon Central
  Wiki, das koreanische Pokémon-Wiki (Fandom) und Bulbapedia.
- Wetterdaten von [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0).
- Schachdaten aus der [chess.com Published-Data API](https://www.chess.com/news/view/published-data-api).
- Bibliotheken: Arduino_GFX (moononournation), SensorLib und XPowersLib (Lewis
  He), U8g2 (olikraus), ArduinoJson (Benoît Blanchon), WebSockets (Markus
  Sattler).
- Regionslandschaften: für dieses Projekt mit KI erstellt.

## Lizenz

- Code: CC BY-NC-ND 4.0 ab dem 21. Dezember 2026, siehe [LICENSE](LICENSE).
  Nur für den privaten Gebrauch: Du darfst es bauen, damit spielen und unveränderte Kopien
  kostenlos weitergeben, aber es nicht verkaufen, keine Boards oder Bausätze verkaufen, auf denen es läuft, kein Geld
  für die Installation verlangen und keine geänderten Versionen teilen. Früher veröffentlichte Kopien behalten ihre
  Lizenz (MIT bis zum 28. November 2026, CC BY-NC-SA 4.0 bis Version
  2026.12.20), und die Zeilen, die noch aus dem MIT-lizenzierten Upstream v1.18 stammen, bleiben
  MIT.
- Sprites (`tools/sdcard/mons`): CC BY-NC 4.0, aus PMD SpriteCollab. Bitte nicht
  kommerziell nutzen.
- Das 3D-Gehäuse des Upstream-Projekts auf MakerWorld: CC BY-NC-SA. Das 3D-Modell auf der Website
  (`website/public/models/tamapoke_case.glb`) basiert darauf und steht unter derselben
  Lizenz; siehe [website/case3d](website/case3d/README.md).
- Pokémon-Namen und -Figuren gehören ihren Rechteinhabern.
