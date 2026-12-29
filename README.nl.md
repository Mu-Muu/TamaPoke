<div align="center">

<img src="docs/banner.png" alt="TamaPoke op het ronde scherm: standby-klok, Pokémon-kaart, de tuin (hoofdscherm), regiocover van de Pokédex en winkel" width="100%">

# TamaPoke with Chess

Een lief Pokémon-huisdier dat leeft van echte potjes op **chess.com**.<br>
Schaak, verdien punten en geef ze uit aan snoepjes, eieren en drankjes voor een maatje dat dag na dag opgroeit<br>
in een kleine pixeltuin, met vriendjes uit de wei, eieren die in hun eigen tempo uitkomen en elke ochtend een nieuwe plek om te bezoeken.

[![chess.com](https://img.shields.io/badge/chess.com-games%20%E2%86%92%20points-81B64C?logo=chessdotcom&logoColor=white)](#waarom-dit-project)
[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://mu-muu.github.io/TamaPoke/web/?lang=nl)
[![Pokémon](https://img.shields.io/badge/Pok%C3%A9mon-1025-FFCB05)](#in-cijfers)
[![Animatieframes](https://img.shields.io/badge/animation%20frames-97%2C162-8E6BD8)](#in-cijfers)
[![Board](https://img.shields.io/badge/board-ESP32--S3%20AMOLED%201.75-E7352C?logo=espressif&logoColor=white)](#hardware)
[![UI](https://img.shields.io/badge/UI-11%20languages-4C9BE8)](README.zh-CN.md)

**[chess.com-punten](#waarom-dit-project)** · **[In cijfers](#in-cijfers)** · **[Wat is er anders](#verschillen-met-upstream)** · **[Hardware](#hardware)** · **[Behuizing](#3d-geprinte-behuizing)** · **[Bouwen en flashen](#bouwen-en-flashen)** · **[Zo speel je](#zo-speel-je)**

[English](README.md) · [简体中文](README.zh-CN.md) · [Español](README.es.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Português](README.pt.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · **Nederlands**

<a href="https://mu-muu.github.io/TamaPoke/?lang=nl#build"><img src="docs/demo.gif" alt="Het echte bordje in zijn behuizing op een bureau: een besneeuwde kerstavond in de tuin, en het huisdier krijgt een snack" width="360"></a>

</div>

**[Website](https://mu-muu.github.io/TamaPoke/?lang=nl)**: broed een ei uit, probeer een schaakpuzzel en loop een race in je browser, en bekijk een [filmpje van het echte bordje](https://mu-muu.github.io/TamaPoke/?lang=nl#build). Nieuw in het spel? Lees de **[spelersgids](https://mu-muu.github.io/TamaPoke/guide/?lang=nl)**.

**[Installeer het vanuit je browser](https://mu-muu.github.io/TamaPoke/web/?lang=nl)** (Chrome of Edge op een computer, geen Arduino nodig).

Een virtueel Pokémon-huisdier voor de **Waveshare ESP32-S3-Touch-AMOLED-1.75** (rond
466×466 AMOLED-scherm met touch). Het begon als
[socquique/TamaPoke](https://github.com/socquique/TamaPoke) v1.18 en is sindsdien
zelfstandig verder ontwikkeld, als een rustigere, zachtere levenssimulatie: alle **1025** soorten, een interface in **elf
talen**, geen gevechten, en een huisdier dat dag na dag opgroeit in een eigen
tuin, waar vriendjes uit de wei komen spelen, eieren uitkomen en reizen beginnen.

> [!IMPORTANT]
> **Alleen voor persoonlijk gebruik.** Je mag het bouwen en er zelf mee spelen. Het
> verkopen, bordjes of kits verkopen waarop het draait, geld vragen voor installatie en
> aangepaste versies delen is niet toegestaan. De code valt onder CC BY-NC-ND 4.0; de sprites komen
> van PMD SpriteCollab (CC BY-NC 4.0). Pokémon is © Nintendo / Creatures /
> GAME FREAK / The Pokémon Company; dit project is niet verbonden aan of
> goedgekeurd door hen. Zie [Credits](#met-dank-aan) en [Licentie](#licentie).

## In cijfers

| | |
|---|---|
| **1.025** | Pokémon in de Pokédex, uit negen regio's. 983 daarvan zijn geanimeerd en kun je grootbrengen. |
| **97.162** | animatieframes in 16.098 animaties: lopen, slapen, eten, huppelen… Allemaal getekend door de tekenaars van [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab). |
| **973 + 41** | shiny-vormen en Mega-vormen |
| **201** | plekken om naartoe te reizen, op eigen pixelartkaarten. Schemering, nacht, regen en winter geven ze 1.275 verschillende aanzichten. |
| **72** | gyms, plus een Elite Four en een Kampioen in elk van de negen regio's |
| **11** | sportonderdelen, 13 feestdagen en 15 medailles |
| **11** | talen, met elk 696 teksten op het scherm |
| **1.324** | automatische tests die de spelregels controleren |

Met een script geteld uit de bestanden van versie 2026.12.29. De overige 42 Pokémon hebben nog
geen geanimeerde sprites: ze hebben alleen een nummer en een naam in de Pokédex.

## Waarom dit project

Ik heb dit gemaakt voor mijn dochter. Ze is dol op schaken, maar zoals elk kind heeft ze
soms geen zin om te oefenen. Daarom leeft dit huisdier van schaken: de potjes die ze op
chess.com speelt worden punten, en met die punten koopt ze snoepjes, drankjes, eieren en
accessoires voor haar maatje.

**Speel op chess.com → het bordje werkt elke nacht bij → met punten koop je snoepjes, eieren en
drankjes → de volgende ochtend juicht het huisdier over de potjes van gisteren.**

- Alleen echte potjes tellen: potjes met 10+ minuten basistijd, of daily-potjes.
  Blitz, bullet en potjes tegen bots tellen niet. Winst geeft 10 punten, remise 7
  en verlies 5 (van een verloren potje leer je net zoveel als van een gewonnen), en nieuwe persoonlijke
  records (rating, tactiek, Puzzle Rush) geven bonussen, dus oefenen loont.
- Al het andere levert maar een paar puntjes op (stappen, een kleine oogst in de
  wei), zodat schaken de belangrijkste manier blijft om punten te verdienen.
- Basiszorg (eten, spelen, bad, slapen) is altijd gratis. Niet schaken doet het
  huisdier nooit kwaad; schaken maakt zijn leven alleen rijker.
- Het bordje werkt één keer per nacht bij, en de volgende dag juicht het huisdier over
  de potjes van gisteren ("Je won 3 potjes!").
- Het leest alleen de openbare gegevens van chess.com voor één gebruikersnaam (de
  [Published-Data API](https://www.chess.com/news/view/published-data-api)):
  geen login, geen wachtwoord, en er wordt nooit iets op chess.com geplaatst.
- De gebruikersnaam vul je in op de wifi-instelpagina van het bordje (zie [wifi](#wifi)),
  dus ook de versie uit de web-installer verdient schaakpunten. Bouw je de firmware
  zelf, dan kun je ook een standaardnaam instellen in `config_private.h` (zie
  [Persoonlijke instellingen](#persoonlijke-instellingen)).

## Verschillen met upstream

| | Upstream v1.18 | TamaPoke with Chess |
|---|---|---|
| Soorten | Gen 1 (151) | Gen 1-9 (1025), één Pokédex-pagina per regio |
| Talen | 8 | 11: Engels, Vereenvoudigd Chinees, Spaans, Frans, Duits, Italiaans, Portugees, Japans, Koreaans, elk met de officiële namen van Pokémon, gymleiders en badges, plus Russisch en Nederlands (met de Engelse namen) |
| Opgroeien | +1 level per uur, evolutie op level, gevechtsstats, balminigame | evolutie op leeftijd met passende levels, een dag Mega-evolutie, karakters, ziekte, krachten, geen gevechten |
| Toernooi | — | elf onderdelen tegen twee willekeurige Pokémon (atletiekbaan, zwembad, springen, tillen, klimmen, duiken, schaatsen, fakkelloop, veldloop), beslist door stats en type, zonder vechten |
| Gyms | — | 8 gyms per regio (72), 3-tegen-3 teamwedstrijden tegen de leiders en hun Pokémon uit de anime, badges, Elite Four en Kampioen |
| Spelen | — | boomgaard, vissen, mijn en schatzoeken per type; kosten schaakpunten, leveren fruit op om mee te trainen, eieren en Mega-steenscherven |
| Vrienden | — | zet twee bordjes naast elkaar om vrienden te worden: samen spelen, cadeaus, Pokémon uit de wei ruilen, foto's, samen racen en gyms doen; uit elkaars buurt: bezoekjes, postkaarten, cadeaus, spraakberichten (met een eigen brievenbus) en uitnodigingen om een hele dag, een logeerpartij of een werkdag te blijven (alles versleuteld) |
| Op zichzelf | — | gedragsplanner, tekstballonnen, zorgt voor zichzelf als het aan de lader hangt |
| Verzameling | Pokédex-galerij, reeks, band, medailles | plus wei, album, cijferpagina, accessoires |
| Punten | — | chess.com-potjes, stappen (ook van een iPhone), hockeytraining, regiobeloningen → winkel en spelen |
| Hoofdscherm | achtergronden per biotoop en tijd van de dag | een pixeltuin van bovenaf gezien (het oude close-upbeeld staat nog in de opties) |
| Tuinleven | — | drie vriendjes uit de wei thuis met 29 scènes samen, eieren met een timer, reizen naar 201 eigen plekken, een kaartboek met stempels en postkaarten |
| Wereld | — | echt weer, zonsopgang/-ondergang, seizoenen, feestdagen, landschappen per regio |
| Ouders | — | een speeltimer: een tijdje spelen, daarna gaat het bordje op slot om te rusten; alleen met de oudercode stopt de rust eerder |
| Extra's | batterij, dimmen, web-installer | plus standby-klok, NTP-tijd, SD-kopie (dagelijks of wanneer je wilt), optionele Stack-chan-besturing |

## Hardware

- [ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  (Standard of -G; upstream meldt dat de "-B"-versie in een behuizing komt die
  niet past, en de "1.75C" is een ander bordje).
- Een microSD-kaart (FAT32) voor de sprites, de reiskaarten, de wei, het album en de kopieën.
- Optioneel: een 3.7 V LiPo met een MX1.25-stekker (let op de polariteit), en een klein
  luidsprekertje op de MX1.25-luidsprekeraansluiting.
- Optioneel: de 3D-geprinte Poké Ball-behuizing van upstream
  ([MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)),
  met 3 M2×4 mm-schroeven en 4 schijfmagneten (6×2 mm). Zie
  [3D-geprinte behuizing](#3d-geprinte-behuizing).

### 3D-geprinte behuizing

De behuizing is de Poké Ball van het originele project op
[MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi),
een remix van [“Pokeball” door yoyothechicken](https://makerworld.com/es/models/839922-pokeball).
Het bordje zit in de rode bovenhelft, met het scherm schuin naar je toe; de
optionele accu en speaker gaan in de witte onderhelft. De printbestanden en
printinstellingen staan op de MakerWorld-pagina. De firmwarestappen daar zijn voor het
originele project: gebruik voor dit project de [webinstaller](#webinstaller).

Naast de geprinte onderdelen (twee helften, een scharnierring, het kapje voor de aan/uit-knop, de
knop en de 4 uitlijnpinnen) heb je nodig:

- 3 M2×4 mm-schroeven en een kleine kruiskopschroevendraaier
- 4 schijfmagneten, 6×2 mm
- een beetje lijm voor de knop
- optioneel: een LiPo-accu van ongeveer 42 × 25,5 × 11 mm en een speaker van ongeveer
  30,5 × 20,5 × 6,7 mm (de maten van de MakerWorld-pagina); met een rechte USB-C-kabel
  laad je hem op via de sleuf in de zijkant, zonder de bal te openen

In elkaar zetten:

1. **Flash eerst de firmware en maak de SD-kaart klaar**, nu je nog makkelijk bij het bordje kunt
   (zie [Bouwen en flashen](#bouwen-en-flashen)).
2. **Bordje:** leg het in de bovenhelft met het scherm naar buiten door het
   venster en zet het vast met de 3 M2×4 mm-schroeven. Draai ze alleen aan tot het bordje
   niet meer wiebelt. Plaats het voorzichtig: buig of trek nooit aan de flexkabel van het scherm,
   anders kan het scherm kapotgaan.
3. **Aan/uit-knop** (alleen bij de print met "externe aan/uit-knop"): zet het
   geprinte kapje over de PWR-knop van het bordje.
4. **Accu en speaker** (optioneel): leg ze in hun vakjes in de onderhelft
   en sluit ze aan op de BAT- en SPK-aansluiting van het bordje.
5. **Uitlijnpinnen:** duw de 4 pinnen in de gaatjes in de rand, de twee van 8 mm
   achteraan en de twee van 6 mm vooraan.
6. **Magneten:** druk de 4 magneten in hun uitsparingen. Controleer of de twee
   helften elkaar aantrekken voordat je iets vastlijmt.
7. **Scharnier:** klik beide helften op de scharnierring. De print-in-place-ring is de
   makkelijkste; draait hij niet soepel, print dan de andere ring en duw een kort
   stukje filament van 1,75 mm erdoor als scharnierpen. De bal gaat nu open
   als een schelp en de magneten houden hem dicht.
8. **Knop:** duw de binnenste knop in de buitenste en lijm hem op een van
   de helften.

## Bouwen en flashen

De makkelijkste manier is de [webinstaller](#webinstaller): je hebt alleen een browser
nodig. Wil je de firmware zelf bouwen, zie dan [Bouwen met Arduino](#bouwen-met-arduino).

### Webinstaller

1. Open op een computer de [webinstaller](https://mu-muu.github.io/TamaPoke/web/?lang=nl)
   in **Chrome** of **Edge** (andere browsers kunnen niet met USB-apparaten praten).
2. Sluit het bordje aan met een USB-C-kabel, klik op **TamaPoke installeren** en kies de
   poort van het bordje. Dit duurt ongeveer een minuut.
3. **Erase device:** vink dit alleen aan bij een nieuw bordje of een bordje met andere
   firmware. **Bij een update laat je het uit:** de installer schrijft dan alleen
   het programma, dus je Pokémon, punten, vrienden en wifi blijven bewaard. Vink je het
   wel aan, dan wordt het bordje gewist, je Pokémon ook.
4. Zie je geen poort? Probeer een andere kabel (sommige kabels laden alleen op), of houd **BOOT**
   ingedrukt terwijl je het bordje aansluit.
5. **SD-kaart:** klik op dezelfde pagina op **Download de SD-bestanden** (of haal
   `tamapoke-sd.zip` uit de
   [nieuwste release](https://github.com/Mu-Muu/TamaPoke/releases/latest)),
   pak het uit, kopieer de map `mons` naar de hoofdmap van een FAT32-microSD-kaart, stop
   de kaart in het bordje en start het opnieuw op. Zie [SD-kaart](#sd-kaart).
6. **Wifi:** veeg omlaag naar **OPTIES** en tik op **wifi** (zie [Wifi](#wifi)).

De installerversie heeft neutrale instellingen: Engelse menu's (de taal wijzig je
bij **OPTIES**), tijd en weer voor de plek van je internetverbinding (gevonden
zodra het bordje online is) of voor een stad die je op de wifipagina invult, en
chess.com-punten zodra je op diezelfde pagina een gebruikersnaam invult.

### Bouwen met Arduino

Arduino-core **esp32 3.3.x** (getest met 3.3.10) en deze bibliotheken
(geteste versies):

| Bibliotheek | Versie | Gebruikt voor |
|---|---|---|
| GFX Library for Arduino | 1.6.9 | CO5300-scherm via QSPI, framebuffer in PSRAM |
| SensorLib | 0.5.1 | CST9217-touch, PCF85063-RTC, QMI8658-IMU |
| XPowersLib | 0.3.3 | AXP2101-stroombeheer en PWR-knop |
| U8g2 | 2.36.19 | lettertypen |
| ArduinoJson | 7.4.3 | chess.com, Open-Meteo, MCP |
| WebSockets (Markus Sattler) | 2.7.2 | Stack-chan / xiaozhi MCP |

Bordinstellingen: **ESP32S3 Dev Module**, Flash **16MB**, PSRAM **OPI**,
partitie **16M Flash (3MB APP/9.9MB FATFS)**, USB CDC On Boot **Enabled**.

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" --output-dir build .
arduino-cli upload --fqbn "$FQBN" -p /dev/cu.usbmodemXXXX --input-dir build .
```

De eerste 76 reiskaarten zijn nog een extra bestand, [`web/firmware/places.bin`](web/firmware/places.bin), dat je één keer schrijft naar
de `ffat`-partitie (een firmware-update laat het staan; de webinstaller schrijft het ook). De kaarten van alle
201 plekken staan op de [SD-kaart](#sd-kaart). Zo schrijf je het bestand:

```bash
esptool --chip esp32s3 --port /dev/cu.usbmodemXXXX write-flash 0x610000 places.bin
```

### Persoonlijke instellingen

Naam van de eigenaar, chess.com-gebruikersnaam, weercoördinaten en tijdzone staan in
`config_private.h`, dat door git genegeerd wordt (een stad of gebruikersnaam op de
wifipagina gaat voor). Kopieer
[`config_private.example.h`](config_private.example.h) naar `config_private.h`
en vul het in. Zonder dit bestand bouwt de firmware met neutrale voorbeeldwaarden uit
[`config.h`](config.h) (locatie via de verbinding, chess.com-gebruikersnaam
alleen via de wifipagina).

| Instelling | Wat het doet |
|---|---|
| `OWNER_NAME` | naam die in een paar zinnetjes terugkomt ("Ik hou van je, …!", verjaardag); max. 16 bytes |
| `CHESS_USER` | standaard chess.com-gebruikersnaam; een naam op de wifipagina gaat voor; leeg = alleen via de wifipagina |
| `WX_LAT`, `WX_LON`, `WX_TZ` | weerlocatie en IANA-tijdzone (`/` geschreven als `%2F`); zonder deze waarden (en zonder stad op de wifipagina) zoekt het bordje zijn locatie via de internetverbinding |
| `LOCAL_TZ` | POSIX-tijdzonestring voor NTP |
| `TZ_STD_OFFSET_H`, `TZ_DST_NA` | standaard UTC-verschil in uren, en of de zomertijdregel van de VS/Canada geldt (niet gebruikt als de plek van de wifipagina of de verbinding komt: dan neemt de klok het huidige tijdsverschil van die plek over van Open-Meteo, zomertijd inbegrepen) |
| `MAILBOX_URL`, `MAILBOX_KEY` | brievenbus voor post met vrienden; standaard ntfy.sh, niets in te stellen. Voor je eigen Cloudflare Worker: het adres en de sleutel daarvan (zie "Vrienden" hieronder) |

### SD-kaart

Download `tamapoke-sd.zip` van de
[nieuwste release](https://github.com/Mu-Muu/TamaPoke/releases/latest), pak het uit en kopieer de map `mons`
die erin zit naar de hoofdmap van de kaart, zodat de bestanden in `/mons/` komen (ongeveer 320 MB: sprites, shiny-sprites,
Pokédex-plaatjes, de 9 regiolandschappen en de reiskaarten). In de map
[`tools/sdcard/mons`](tools/sdcard/mons) in deze repository staan dezelfde plaatjes, maar niet de
7 bestanden met reiskaarten. Met `python3 tools/send_sd.py` kun je ook bestanden via USB versturen, maar voor de hele set gaat dat traag.

**Speel je al? Zet de nieuwe reiskaarten erbij** zonder opnieuw te beginnen. Werk eerst het programma bij
(stap 3 hierboven, met "Erase device" uitgevinkt). Kies daarna een van deze manieren:

- **Met de kabel:** laat de SD-kaart in het bord zitten, open de
  [web-installer](https://mu-muu.github.io/TamaPoke/web/?lang=nl) en druk op **Nieuwe kaarten sturen**. Het duurt ongeveer een minuut en het
  scherm staat zolang stil. Opnieuw opstarten is niet nodig. Wordt het onderbroken, druk dan nog een keer op de knop: het
  versturen gaat verder met wat er nog ontbreekt.
- **Met een kaartlezer:** download `tamapoke-maps.zip` van de
  [nieuwste release](https://github.com/Mu-Muu/TamaPoke/releases/latest) en pak het bestand uit. Zet het bord
  uit, haal de SD-kaart eruit en kopieer de 7 bestanden **in** de map `mons` op de SD-kaart. Vervang de map zelf
  niet: de plaatjes van de Pokémon zitten erin. Stop de SD-kaart terug en zet het bord aan.

**De kaart moet FAT32 zijn.** Kan het bordje de kaart niet lezen, dan werkt het verder zonder
kaart en blijft de kaart onaangeroerd: formatteer hem op een computer als FAT32 (dit wist alles wat op de SD-kaart staat), kopieer de bestanden
opnieuw en start het bordje opnieuw op.

**Staat er tijdens het spelen Controleer de SD-kaart op het scherm,** dan kon het bordje de reiskaarten niet lezen. Duw de SD-kaart
helemaal in de gleuf: het bordje probeert het vanzelf opnieuw en gaat verder. Staat er **SD-kaart erin en herstart**, stop
dan je SD-kaart in het bordje en start het opnieuw op.

### Wifi

Tik in **OPTIES** op **Wifi**. Het bord opent een toegangspunt met de naam
`TamaPoke`; maak er met een telefoon verbinding mee en open `192.168.4.1` (de pagina is in de
taal van het bord). Vul tot drie netwerken in (bijvoorbeeld thuis, school en een
telefoonhotspot: het bord kiest het sterkste netwerk dat het ziet; alleen 2.4 GHz, dus
zet bij een iPhone-hotspot Maximaliseer compatibiliteit aan; openbare wifi met een inlogpagina,
zoals op vliegvelden en in hotels, werkt niet, omdat het bord die niet kan accepteren; gebruik daar dus een
telefoonhotspot), en eventueel
je stad en je gebruikersnaam op chess.com. De stad bepaalt de tijdzone van de klok
(met zomertijd) en het weer; hebben meerdere plaatsen dezelfde naam, zet dan
de staat of het land achter een komma (`Springfield, IL`, `Lyon, France`). Het
bord zoekt de stad op bij [Open-Meteo](https://open-meteo.com/en/docs/geocoding-api)
zodra het weer online is, toont "Stad opgeslagen" (of "Stad onbekend"), en de
pagina laat daarna zien welke plaats het vond. Zonder stad zoekt een bord zonder eigen locatie
in `config_private.h` (zoals de versie van de webinstaller) de plaats op via
zijn internetverbinding met [ipapi.co](https://ipapi.co/) zodra het online is
(die dienst ziet het openbare IP-adres van het bord, net als elke site waarmee het
praat). De klok volgt de tijdzone van de telefoon die deze pagina opsloeg (de
pagina leest die uit de instellingen van de telefoon), want het internetpunt van de provider
kan ver weg liggen, zelfs in een andere tijdzone; dan komt het weer uit
de stad waar de tijdzone van de telefoon naar heet (`America/Chicago` → Chicago). Met
een VPN of sommige telefoonhotspots kan de plaats verkeerd zijn; een stad die je
hier invult, gaat dan voor. Het vakje **Makkelijke regio's** is voor een sneller spel: een regio
opent de volgende zodra er 10 Pokémon uit zijn geregistreerd, in plaats van alle
gewone en zeldzame (regio's die al open zijn, blijven open als je het uitzet). Het laatste veld, **Stack-chan-spraakbesturing**, is alleen
voor een Stack-chan of een andere xiaozhi-spraakassistent (zie
[Stack-chan / xiaozhi](#stack-chan--xiaozhi-optioneel)); laat het anders
leeg. Alles wordt alleen op het bord bewaard en nooit meer getoond (de pagina
geeft alleen aan welke netwerken bewaard zijn, en toont de gevonden stad). Laat een veld leeg om te houden wat er
al stond, of vul `-` in om een netwerk te wissen (bij de naam), de stad (terug naar
de standaard, of naar de plaats die via de verbinding is gevonden), de gebruikersnaam of het adres voor spraakbesturing. Na een nieuwe gebruikersnaam legt het volgende bijwerken
alleen de huidige stand van dat account vast.

## Zo speel je

### Schermen

Het hoofdscherm is de **TUIN**, van bovenaf gezien: je maatje loopt er overal rond, voor en achter
dingen langs, met de vriendjes uit zijn wei, de eieren die je neerlegde en een wegwijzer om te [reizen](#op-reis). De tuin
volgt het licht, het weer, de seizoenen en de feestdagen. Wil je maar voor één
Pokémon zorgen, zet dan in de opties **ZICHT** aan: de oude close-up van je maatje alleen voor het
landschap van zijn regio. Zolang er eieren in de tuin liggen of je maatje op reis is, zie je nog steeds de tuin of de reiskaart,
en het bordje vertelt je wanneer ZICHT terugkomt. (Uitkomen, evolueren en afscheid nemen zie je altijd in die close-up.)

Vanaf het hoofdscherm:

| Gebaar | Opent |
|---|---|
| veeg naar **rechts** | Pokédex: één omslag per regio, veeg door naar de volgende regio, tik op een omslag voor het raster (omhoog/omlaag voor pagina's, tik op een Pokémon voor details) |
| veeg naar **links** | eropuit: de wei (albumknop onderaan), het toernooi, de Gyms, spelen, vrienden en het kaartboek |
| veeg **omhoog** | de kaart van je Pokémon: profiel, krachten, medailles (veeg naar links/rechts voor pagina's) |
| veeg **omlaag** | opties: klok (24 uur, of 12 uur met AM/PM), temperatuureenheid (°C/°F), hoofdscherm (**TUIN**, of **ZICHT** voor de close-up van je maatje alleen), batterijpercentage altijd zichtbaar in de tuin (staat eerst uit), geluid (hard, gewoon, zacht of stil), wifi, taal, kopie (nu maken of terugzetten), cijfers, helderheid van het scherm (drie standen), schaakuitslagen nu bijwerken, en een hangslotje voor de [speeltimer](#speeltimer-voor-ouders) van de ouders |
| tik op de **punten** bovenaan | winkel (spullen, eieren, verkleedspullen) |
| **houd** je Pokémon **ingedrukt** | stuur hem naar de wei, of laat hem vrij |

Knoppen onderaan: **Eten** (bes, snoepje, medicijn), **Spelen**,
**Licht** (slapen / wakker worden) en **Bad** (ruimt poep op). De ring om elke
knop toont die behoefte. Als je maatje slaapt, worden Eten, Spelen en Bad grijs.

Tik op je maatje voor zijn naam, hoe hij zich voelt en de **batterij**. In de tuin toont
de bovenste regel alleen de tijd en je punten; de batterij verschijnt vanzelf tijdens het opladen of onder de 20%.
Wil je het percentage altijd zien, zet dan in de opties de batterijknop (**%**) onder de klok aan.
(De weergave ZICHT toont de batterij altijd.)

Je Pokémon aanraken: tik om hem te aaien, strijk heen en weer, tik twee keer om hem te laten
huppen, por in zijn hoofd of buik, kietel hem (te veel en hij wordt boos), sleep hem
om te lopen, teken een rondje om hem te laten draaien. Kantel je het bord, dan loopt hij naar beneden,
leg je het met het scherm omlaag, dan gaat hij slapen, en flink schudden maakt hem duizelig.

<table><tr><td align="center"><img src="docs/screenshots/en/tap_pet.png" width="220" alt="Tik op je maatje: naam, stemming en batterij"><br>Tik op je maatje: naam, stemming en batterij</td><td align="center"><img src="docs/screenshots/en/sleep.png" width="220" alt="Hoofdscherm ('s nachts in slaap)"><br>Hoofdscherm ('s nachts in slaap)</td><td align="center"><img src="docs/screenshots/en/card.png" width="220" alt="Kaart van je Pokémon"><br>Kaart van je Pokémon</td><td align="center"><img src="docs/screenshots/en/settings.png" width="220" alt="Opties"><br>Opties</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/scene_view.png" width="220" alt="De weergave ZICHT (opties)"><br>De weergave ZICHT (opties)</td><td align="center"><img src="docs/screenshots/en/stats.png" width="220" alt="Cijfers"><br>Cijfers</td><td align="center"><img src="docs/screenshots/en/standby.png" width="220" alt="Standby-klok"><br>Standby-klok</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/activities.png" width="220" alt="Eropuit (veeg naar links)"><br>Eropuit (veeg naar links)</td></tr></table>

### Verzorging

- Vier behoeften van 0 tot 100: eten, plezier, energie en hygiëne. Ze dalen elke
  minuut als hij wakker is en veel langzamer als hij slaapt. Poep verlaagt de hygiëne.
- Een behoefte op 10 of lager telt als een **foutje** (hooguit één per uur).
  Twee of meer hoopjes poep, te zwaar zijn of een behoefte op 20 of lager kan hem
  **ziek** maken: geef medicijn, anders telt elke 2 uur ziek als een foutje. Blijft hij
  10 minuten ziek en wakker, dan pakt hij zelf een medicijn uit de tas.
  Hij geeft nooit je punten uit: zonder medicijn in de tas blijft hij
  ziek tot jij hem er een geeft.
- Staan alle vier behoeften een uur op 0, dan verschijnt er een knop om weg te lopen.
- **Nacht:** brandt het licht nog, dan valt hij om 23:00 vanzelf in slaap en
  wordt hij om 07:00 wakker. Zet je het scherm uit met PWR, dan gaat hij ook slapen, en
  alleen nog een druk op PWR zet het weer aan: aanraken doet dan niets, dus hij
  wordt niet wakker in een broekzak (lag het bord met het scherm omlaag, dan werkt omdraaien
  ook).
- **Op de batterij:** na 5 minuten zonder aanraking gaat het scherm
  vanzelf uit en gaat hij slapen, precies alsof je op PWR drukte, dus zijn
  behoeften dalen nauwelijks als je weg bent. Druk op PWR om hem te wekken. Met de stekker erin
  blijft het scherm aan en toont het de standby-klok.
- **Zelfzorg:** zit de stekker erin en raakt niemand hem 10 minuten aan,
  dan brengt hij elke behoefte onder 40 terug naar 50, één per minuut, en hij wordt
  niet ziek. Dat doet hij stilletjes: geen animatie, geen geluid, en de
  standby-klok blijft aan. Dit telt niet als jouw verzorging.
- **Karakters** (geloot bij het uitkomen; een munt uit de winkel loot een nieuw): rustig,
  smulpaap, speels, netjes, lui. Eén behoefte daalt iets sneller en zijn favoriete
  verzorging levert meer op.

<table><tr><td align="center"><img src="docs/screenshots/en/care_feed.png" width="220" alt="Eten geven"><br>Eten geven</td><td align="center"><img src="docs/screenshots/en/care_bath.png" width="220" alt="In bad"><br>In bad</td><td align="center"><img src="docs/screenshots/en/care_pat.png" width="220" alt="Over de kop aaien"><br>Over de kop aaien</td></tr></table>

### Opgroeien

- Evolutie gaat op **leeftijd**, voor elke lijn hetzelfde: de eerste na 3 dagen, de
  tweede na 5 dagen. Elk foutje in de verzorging stelt dat 2 uur uit en alle balkjes moeten
  op 40 of hoger staan. Is het zover, dan kies je met een knop: evolueren of in de
  huidige vorm blijven.
- Het **level** volgt de evolutie: in elke fase klimt het naar het level waarop die
  soort in de games evolueert (Bulbasaur 16, Ivysaur 32), precies op het moment dat hij
  moet evolueren. In een eindvorm, of zolang hij wacht op evolutie, stijgt hij elke
  4 uur een level, tot 100. Medailles bij level 10, 20 en 30.
- In de eindvorm vraagt hij na **7 dagen** of hij met pensioen mag (je kunt kiezen om nog
  even samen te blijven). Daarna gaat hij naar de **wei**, waar je hem altijd
  terug kunt halen; het album bewaart de pagina en je broedt een nieuw ei uit.
- **Krachten** (0-100, geen gevechten): kracht (krachtdrank) remt het verlies van energie
  tot 50%, snelheid (sneldrankje) remt het verlies van blijheid tot 50%, en
  conditie groeit met 1 per 3 uur goede zorg (scherm uit telt overdag mee;
  nachtrust en licht uit pauzeren het) en verkleint de kans om
  ziek te worden tot 60%. Het fitdrankje is niet te koop: het duikt op in het
  gras op het hoofdscherm en bij schattenjachten in Spelen, en wacht op de
  oogstpagina van de tas. In het toernooi en de Gyms helpt elke kracht daar waar
  zijn waarden tellen: kracht bij Aanval, snelheid bij Snelheid, conditie bij HP en
  Verdediging.

<table><tr><td align="center"><img src="docs/screenshots/en/abilities.png" width="220" alt="Krachten"><br>Krachten</td><td align="center"><img src="docs/screenshots/en/medals.png" width="220" alt="Medailles"><br>Medailles</td></tr></table>

### Punten en winkel

Je begint met 10 punten. Basiszorg is gratis.

- **chess.com** (zodra een gebruikersnaam is ingevuld op de wifi-pagina of in
  `CHESS_USER`): één keer per dag bijgewerkt om middernacht, bij
  de volgende opstart, of met **Bijwerken**. Een partij met 10+ minuten bedenktijd of een
  daily-partij geeft 10 punten voor winst, 7 voor remise en 5 voor verlies; partijen
  zonder klok (bots) tellen niet. Een nieuwe beste rapid- of daily-rating geeft 20, elke nieuwe honderd in rapid
  50, een nieuw record bij tactics of Puzzle Rush 10. De eerste keer bijwerken, en de eerste keer na
  een nieuwe gebruikersnaam, legt alleen je huidige scores vast.
- **Stappen** via de bewegingssensor, ook met het scherm uit (niet als het
  bord met lang drukken is uitgezet): 1 punt per 1000 stappen (max. 5 per dag),
  en 10 extra op de dag dat je 10.000 haalt. Een iPhone kan zijn eigen telling sturen
  (zie [Stappen van een iPhone](#stappen-via-een-iphone)); de hoogste van de twee telt.
- Een regio-Pokédex vol maken: 200 punten, een kroon en een shiny legendarisch ei
  uit die regio.
- Elke dag na 07:00 een kleine oogst uit de wei.
- **Beloningen van thuis**: de iPhone van een ouder kan punten geven voor van alles (klusjes,
  lezen, een goede dag), zoveel als de ouder wil (zie [Beloningen vanaf de iPhone van een ouder](#beloningen-via-de-iphone-van-een-ouder)).

| Voorwerp | Punten |
|---|---|
| Snoepje (blij en eten, maar je wordt er dik van) | 2 |
| Medicijn | 3 |
| Krachtdrank / sneldrankje | 5 per stuk |
| Broeddrank (een ei in de tuin hoeft een dag minder te wachten; één per dag per ei) | 20 |
| Mega-steen (ook bij goud in een toernooi, één per dag) | 150 |
| Munt (geeft je maatje een nieuw willekeurig karakter) | 50 |
| Shiny-amulet | 50 |
| Shiny-snoepje (maakt je maatje meteen shiny) | 500 |
| Gewoon / zeldzaam / legendarisch ei (1 / 3 / 7 dagen tot het uitkomt) | 10 / 50 / 300 |
| Verkleedspullen (strik, bloem, pet, heksenhoed, hoge hoed, kroon) | 15-80 |

Tik op een ei in de tas om het in de tuin neer te leggen, tot drie tegelijk. De maantjes
ernaast zijn de dagen die nog over zijn; een nieuwe dag begint om 07:00. Een ei dat klaar is, wipt en
bederft nooit: tik erop om het uit te broeden. De baby wordt je maatje, en het oude maatje speelt een tijdje met
hem en gaat dan naar de wei. (Zonder maatje en zonder iemand in de wei gaat een ei
meteen open met drie tikken.) De eerste keer dat je het bord elke dag aanzet,
vind je een gewoon ei.

<table><tr><td align="center"><img src="docs/screenshots/en/yard_eggs.png" width="220" alt="Eieren in de tuin"><br>Eieren in de tuin</td><td align="center"><img src="docs/screenshots/en/hatch.png" width="220" alt="Uitkomen"><br>Uitkomen</td><td align="center"><img src="docs/screenshots/en/hatch_play.png" width="220" alt="De baby ontmoet het oude maatje"><br>De baby ontmoet het oude maatje</td></tr></table>

Veeg in de winkel naar links voor de tas, dan de **oogst** (wat je krijgt bij [Spelen](#spelen)), dan verkleden, dan het puntenboekje.

Kopen vraagt eerst (JA / NEE), net als alles in [Spelen](#spelen) dat punten kost.

Het **puntenboekje** is de laatste pagina van de winkel (of tik op de punten bovenaan de winkel): deze week
per dag, verdiende punten (groen) en uitgegeven punten (oranje), waar ze vandaan kwamen (schaken, stappen, hockey, beloningen van thuis, overig) en
waar ze heen gingen (winkel, spelen), en vorige week. Elke maandag toont het hoofdscherm een korte samenvatting van
vorige week.

<table><tr><td align="center"><img src="docs/screenshots/en/shop.png" width="220" alt="Winkel"><br>Winkel</td><td align="center"><img src="docs/screenshots/en/bag.png" width="220" alt="Tas"><br>Tas</td><td align="center"><img src="docs/screenshots/en/accessories.png" width="220" alt="Verkleden"><br>Verkleden</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/shop_confirm.png" width="220" alt="Eerst bevestigen, dan kopen"><br>Eerst bevestigen, dan kopen</td><td align="center"><img src="docs/screenshots/en/points_book.png" width="220" alt="Puntenboekje"><br>Puntenboekje</td></tr></table>

### Verrassingen in het gras

Af en toe ritselt er een graspol op de grond van het hoofdscherm: tik erop om
te vinden wat er verstopt zit. Eén per dag (twee snoepjes, een medicijn, een drankje of een
gewoon ei), één per week vanaf maandag (een zeldzaam ei, een shiny-amulet of twee drankjes: een fitdrankje plus een krachtdrank of sneldrankje,
met blauwe glitters) en één per maand (een legendarisch ei, een Mega-steen of
vijf broeddranken, met gouden glitters). De waardevolste komt eerst. Ze
geven nooit punten.

<table><tr><td align="center"><img src="docs/screenshots/en/grass.png" width="220" alt="Een ritselende graspol"><br>Een ritselende graspol</td></tr></table>

### Op reis

Tik op de **wegwijzer** rechtsonder in de tuin om op
pad te gaan. Elke dag om 07:00 bereikt je maatje een van de 201 plekken: dorpen, stranden,
bossen, grotten, woestijnen en besneeuwde toppen, elk met een eigen bezienswaardigheid. Je
bezoekt alleen plekken in de regio's die je hebt geopend.

- Een kaartje vertelt waar je bent aangekomen. Tik op de **bezienswaardigheid** voor de stempel van die plek.
- **Kaartboek:** de zesde rij in Eropuit (veeg naar links) heeft voor elke reisregio een pagina. Een rode
  stip is een plek met stempel, een witte ring een plek waar je bent geweest en een grijze stip een plek die nog
  komt. Een klein vlaggetje laat zien waar je maatje vandaag is, en een wolk bedekt regio's die nog niet
  open zijn. Tik op de kaart voor postkaarten van de plekken waar je bent geweest. Stempels zijn alleen om te
  verzamelen: ze geven geen punten.
- Elke plek heeft zijn eigen weer, en ook het licht, de seizoenen en de feestdagen veranderen daar.
  (In een grot regent het nooit.)
- Je eieren, de dagelijkse bezoekers uit de wei, eten, spelen en de post reizen mee.
- Een ei onthoudt waar je het neerlegde: Pokémon die bij die plek passen, en in mindere
  mate bij het weer en het tijdstip, komen er vaker uit.
- Om naar huis te gaan tik je op de knop met het **huisje**. Dat duurt een dag: het bord vraagt het eerst, en je
  bent de volgende ochtend om 07:00 thuis. Tot dan kun je nog van gedachten veranderen.

De kaarten zijn originele pixelart en staan op de [SD-kaart](#sd-kaart). De eerste 76 staan ook
op het bord zelf, dus met een SD-kaart zonder de reiskaarten kun je nog steeds naar die plekken.
De laatste regel van de optiespagina laat zien of ze allemaal op de SD-kaart staan: **Reiskaarten 6/6**. Ontbreekt er een bestand of is het verouderd, dan staat de naam ervan op die regel:
zet de reiskaarten opnieuw op de SD-kaart, zoals uitgelegd bij [SD-kaart](#sd-kaart).

<table><tr><td align="center"><img src="docs/screenshots/en/travel_arrive.png" width="220" alt="Ergens nieuw aankomen"><br>Ergens nieuw aankomen</td><td align="center"><img src="docs/screenshots/en/travel_map.png" width="220" alt="Een reiskaart met zijn bezienswaardigheid"><br>Een reiskaart met zijn bezienswaardigheid</td></tr><tr><td align="center"><img src="docs/screenshots/en/map_book.png" width="220" alt="Kaartboek"><br>Kaartboek</td><td align="center"><img src="docs/screenshots/en/postcard.png" width="220" alt="Een postkaart met stempel"><br>Een postkaart met stempel</td></tr></table>

### Pokédex, wei en album

- De 9 regio's gaan op volgorde open: de volgende opent zodra je elke gewone en zeldzame
  soort uit de vorige hebt gevonden. Eieren brengen alleen soorten
  uit open regio's. Staat **Makkelijke regio's** aan op de wifipagina, dan openen 10
  gevonden soorten van een regio de volgende. Zet je het later uit,
  dan blijven regio's die al open zijn gewoon open.
- De **wei** bewaart de maatjes die je erheen stuurt op de SD-kaart. Ze groeien
  langzaam verder (op een derde van de snelheid tot ze oud genoeg zijn om te evolueren,
  daarna op een tiende, en zonder te evolueren), komen gezond terug en
  lopen soms over het hoofdscherm. Soorten in de wei komen niet meer uit
  eieren of evoluties. De wei houdt één van elke soort: zit er al een,
  dan kan een tweede van dezelfde soort er niet in (die kun je wel vrijlaten).
  Tik op het hartje op de pagina van een Pokémon in de wei om er een favoriet van te maken: favorieten
  staan vooraan op de Wei-pagina (de rest volgt op Pokédex-volgorde) en als je Pokémon kiest
  voor de gyms en Spelen.
- **Vrienden thuis:** in de tuin houden drie Pokémon uit de wei
  om de beurt je maatje gezelschap. Ze worden elke dag om 07:00 gekozen.
  Samen spelen ze, delen ze bessen en kweken ze groenten, elke dag een stapje. Af en
  toe kibbelen ze, maar binnen een minuut maken ze het altijd goed, sneller als je
  op de regenwolk tikt of ze allebei aait. Kennen ze elkaar al een beetje en aai je drie keer achter elkaar dezelfde, dan kan de ander
  jaloers worden: aai die dan ook. Hoe meer tijd ze samen hebben, hoe beter ze bevriend
  raken: tik op de bezoeker om zijn hartjes te zien. Goede vrienden staan dichter bij elkaar, eten
  samen en slapen naast elkaar. Vriendschappen worden op de SD-kaart bewaard.
- Het **album** bewaart één pagina per maatje dat vertrokken is, met datums, level,
  medailles en hoe het afliep.
- Eén keer per dag wordt er een **kopie** van het spel op de SD-kaart gezet (wifigegevens zitten er
  niet in). Open in de opties **KOPIE** en tik op **OPSLAAN** voor een
  verse kopie. **HERSTELLEN** zet het spel terug naar die kopie, maatje inbegrepen.
  Beide knoppen vragen het eerst. Is je huidige maatje niet het maatje uit de kopie
  (een andere soort, of een andere Pokémon van dezelfde soort) en heeft de wei er nog geen
  van die soort, dan gaat het eerst naar de wei, zodat je het houdt.
- **Verhuizen naar een ander bord:** Tik op het oude bord op **OPSLAAN**. Flash het nieuwe
  bord en stop er dan de SD-kaart van het oude bord in (daarop staan ook de wei, het album
  en de vriendenfoto's). Staat er een kopie op de kaart, dan toont het keuzescherm
  **HERSTELLEN** met de datum. Tik erop en bevestig zonder een Pokémon te kiezen.
  Stel daarna wifi in, zodat de klok klopt. Werkt het nieuwe bord goed,
  wis dan het oude met de webinstaller, zodat twee borden niet één spel delen.

<table><tr><td align="center"><img src="docs/screenshots/en/dex_cover.png" width="220" alt="Voorblad regio"><br>Voorblad regio</td><td align="center"><img src="docs/screenshots/en/dex_locked.png" width="220" alt="Regio op slot"><br>Regio op slot</td><td align="center"><img src="docs/screenshots/en/dex_grid.png" width="220" alt="Regio-overzicht"><br>Regio-overzicht</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/dex_detail.png" width="220" alt="Pokédex-pagina"><br>Pokédex-pagina</td><td align="center"><img src="docs/screenshots/en/farm.png" width="220" alt="Wei"><br>Wei</td><td align="center"><img src="docs/screenshots/en/album.png" width="220" alt="Album"><br>Album</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_garden.png" width="220" alt="Vrienden thuis: tuinieren"><br>Vrienden thuis: tuinieren</td></tr></table>

### Toernooi

Veeg op het hoofdscherm naar links, tik op **Toernooi** en kies een van de elf onderdelen. Je
maatje neemt het op tegen twee willekeurig gekozen Pokémon, elk onderdeel op zijn eigen
plek. Niemand tikt en niemand vecht: het gaat helemaal vanzelf.

Wie goed scoort, hangt af van wat elke Pokémon is: de stats van zijn soort (elk onderdeel
weegt ze op zijn eigen manier), zijn genen en training, zijn evolutiefase,
Mega-evolutie (+15%) en zijn type. Rivalen krijgen willekeurige genen en training, en bij elk
onderdeel speelt een beetje geluk mee, dus de sterkste wint niet altijd.

| Onderdeel | Wat telt | Typebonus | Plek |
|---|---|---|---|
| Ren 100 m | snelheid | Elektro +15%, Vechten +10% (Steen, Staal -10%) | atletiekbaan met tribunes |
| Horden | rennen en springen | Vechten +15%, Insect +10% (Steen, Staal -10%) | baan met horden |
| Zwem 50 m | snelheid en conditie | Water +25%, IJs +10% (Vuur, Steen -15%) | zwembad met baanlijnen |
| Verspringen | kracht en snelheid | Vechten, Vliegen +15% (Steen, Staal -10%) | aanloop, afzetbalk en zandbak |
| Hoogspringen | kracht | Vliegen +25%, Psycho +15% (Steen, Staal -15%) | lat en mat |
| Tillen | kracht en balans | Vechten +20%, Staal, Steen +15% (Vliegen, Fee, Insect -10%) | podium met spotlights |
| Klimmen | kracht en snelheid | Steen +20%, Grond +15%, Insect +10% (Water, Staal -10%) | klimmuur |
| Duiken | techniek | Water +20%, Psycho, Vliegen, Fee +10% (Vuur, Steen -15%) | duiktoren en zwembad |
| Schaatsen | snelheid | IJs +25%, Fee +10% (Vuur -15%) | ijsbaan |
| Fakkelloop | conditie | Vuur +25%, Draak +10% (Water, IJs -10%) | straat in de stad |
| Veldloop | van alles wat | Duister, Geest +15%, Gif, Gras +10% (Staal, Steen -10%) | bospad met boomstammen |

Een gouden medaille maakt je maatje blij en de eerste van elke dag levert een **Mega-steen** op.
Meedoen maakt het een beetje moe; slapend, ziek of erg moe kan het niet meedoen.

<table><tr><td align="center"><img src="docs/screenshots/en/tournament_menu.png" width="220" alt="Toernooi"><br>Toernooi</td><td align="center"><img src="docs/screenshots/en/tournament_race.png" width="220" alt="Fakkelloop"><br>Fakkelloop</td><td align="center"><img src="docs/screenshots/en/tournament_podium.png" width="220" alt="Podium"><br>Podium</td></tr></table>

### Gyms

Veeg op het hoofdscherm naar links en tik op **Gyms**. Elke regio heeft 8 gyms (72 in
totaal) met de leiders en badges uit de games, en drie Pokémon die elke leider
in de anime gebruikte. Het blijft sport, geen gevechten: elke gym kiest de drie
onderdelen die het best bij zijn type passen, en het is een teamwedstrijd van 3 tegen 3.

- Je team is je maatje plus twee Pokémon die je uit de wei kiest (daar moeten er
  minstens twee zitten). Voor de start kun je wisselen wie welk onderdeel doet; de
  leider zet elk van zijn Pokémon waar die het best is.
- Elk onderdeel is één tegen één: win er twee van de drie en de badge is van jou.
- Gyms gaan open met hun regio en gaan op volgorde: je hebt de badge van de
  vorige nodig. Eén poging per gym per dag.
- Elke gym is moeilijker dan de vorige: de Pokémon van de leiders krijgen betere genen en
  meer training. Een paar teams die in hun eigen onderdelen veel te sterk waren (dat van Leon,
  bijvoorbeeld) zijn wat afgezwakt, zodat een goed verzorgde wei elke League kan winnen.
- Badges 2, 4 en 6 van een regio geven ook een zeldzaam ei, badge 8 een legendarisch ei.
- Met alle 8 badges gaat de **League** van de regio open: de Elite Four en dan de
  Kampioen, de een na de ander (één poging per dag). De eerste overwinning geeft een
  legendarisch ei en een Shiny-amulet.

De gymlijst is ook je badgekoffer: veeg naar links of rechts voor een andere regio.

<table><tr><td align="center"><img src="docs/screenshots/en/gyms_list.png" width="220" alt="Gyms en badges"><br>Gyms en badges</td><td align="center"><img src="docs/screenshots/en/gyms_detail.png" width="220" alt="Een gym"><br>Een gym</td><td align="center"><img src="docs/screenshots/en/gyms_lineup.png" width="220" alt="Team"><br>Team</td></tr></table>

### Spelen

Veeg op het hoofdscherm naar links en tik op **Spelen**. Er zijn vier activiteiten en
elk type hoort bij één ervan. Je maatje gaat mee als het van het juiste type is (wakker, gezond
en niet te moe). Anders kies je er een van het juiste type uit de wei. Verschillende
types verzamelen loont dus.

| Activiteit | Types | Kosten | Hoe | Wat je krijgt |
|---|---|---|---|---|
| Boomgaard | Gras, Insect, Grond, Gif, Fee | 8 per veldje | 3 veldjes in echte tijd: planten, één keer gieten (rijp in 12 u, 24 u zonder water), oogsten | 2-3 stuks fruit |
| Vissen | Water, IJs, Draak | 5 | gooien en dan tikken als de dobber zakt | vissen, parels, af en toe een waterei |
| Mijn | Steen, Staal, Vechten, Vuur | 10 | tik op de steen tot hij breekt | Mega-scherven (10 maken een steen), soms een fossielei |
| Schatzoeken | Normaal, Vliegen, Elektro, Psycho, Geest, Duister | 8 | het gaat een uur op pad, daarna haal je de buit op | snoepjes, medicijnen, drankjes, iets om aan te trekken, heel soms een shiny-amulet |

Spelen **kost punten en levert nooit punten op**: punten komen nog steeds van schaken. Schaken
brengt ook geluk op dezelfde dag: heb je gespeeld, dan krijg je bij elke activiteit één ding extra.
Heb je gewonnen, dan is de kans op zeldzame vondsten twee keer zo groot.

- **Fruit** maakt de training beter: krachtfruit, fitfruit en tempofruit geven
  elk +3, het gouden fruit geeft +3 op alle drie en een volle blijheid. Tot 3 per dag per
  Pokémon helpen (daarna is het alleen een hapje). Training helpt in
  het toernooi en de gyms. Ook Pokémon in de wei kunnen fruit eten (tik het aan
  bovenaan hun pagina in de wei), want teamgenoten in de gym gebruiken hun eigen training.
- **Vis** maakt het buikje vol, een **parel** maakt het dolblij. Vis en fruit staan ook in het
  menu **Voeren** (een tweede rij, als je ze hebt).
- Is je maatje op schattenjacht, dan zie je op het hoofdscherm een bordje
  met de minuten die nog over zijn.

<table><tr><td align="center"><img src="docs/screenshots/en/fun_list.png" width="220" alt="Spelen"><br>Spelen</td><td align="center"><img src="docs/screenshots/en/fun_orchard.png" width="220" alt="Boomgaard"><br>Boomgaard</td><td align="center"><img src="docs/screenshots/en/fun_fishing.png" width="220" alt="Vissen"><br>Vissen</td></tr></table>

### Maatjes: bezoek en post

Heeft een vriend ook zo'n bord, dan kunnen jullie vrienden worden. Veeg op het hoofdscherm naar links en tik op **MAATJES**: **ONTMOET** staat
bovenaan en daaronder staan je vrienden. Beide borden hebben deze firmware of nieuwer nodig.

**Ontmoeten (borden naast elkaar)**: open allebei **ONTMOET**; elk bord vindt het andere als ze dicht bij elkaar zijn.
Tik op het andere bord en zeg op allebei ja; beide schermen tonen dezelfde code van 4 cijfers, en klopt die, dan zijn jullie
vrienden. Zolang de pagina open is, praten de borden rechtstreeks via radio (ESP-NOW) en pauzeert de wifi thuis; die
komt terug als de pagina sluit of na 3 minuten zonder iets te doen.

**Namen**: vrienden zien je onder de naam op het witte label bovenaan de pagina **MAATJES**. Tik erop om je
eigen naam te kiezen, met maximaal 11 letters. Je vrienden krijgen hem als jullie elkaar weer ontmoeten of bij
het volgende bijwerken, zodra hun bord ook een versie met deze functie heeft. Twee vrienden met dezelfde naam?
Open er een en tik bovenaan op de naam om een bijnaam te geven; alleen jouw bord laat die zien. Wil je de
oorspronkelijke naam terug, maak het vak dan leeg en tik op **OK**.

Met een vriend vlakbij:

- **Spelen**: de twee Pokémon rennen, vangen en dansen samen; tikken beide kinderen tegelijk op hun eigen Pokémon, dan geven ze elkaar een high five.
- **Cadeau**: kies iets uit de tas; het gaat alleen weg als de vriend het aanneemt, anders komt het terug.
- **Ruilen**: elk kind kiest één Pokémon uit zijn wei, allebei zien ze het paar, en zeggen ze allebei ja, dan ruilen ze. Alleen Pokémon uit de wei (nooit het maatje), twee verschillende soorten, en nooit een soort die het andere bord al heeft: in de wei, als maatje, in het ei of uit logeren (dan staat er "<vriend> heeft die al"). Pokémon op schattenjacht zijn grijs. Raakt een bericht kwijt of loopt een vriend weg, dan gaat er nooit een Pokémon verloren: in het ergste geval houden ze allebei een kopie.
- **Samen racen en Gyms**: een toernooirace met een derde, willekeurige tegenstander; bij een Gym neemt wie uitnodigt er twee mee en is het maatje van de vriend de derde. Win je samen, dan krijgen beide borden een teamcadeau (een ei, tot 3 per dag; had nog niemand daar gewonnen, dan een zeldzaam ei, of een legendarisch ei bij de league, plus een gouden fruit), en elk bord krijgt ook de badge als die Gym erop open is. Bij gelijke uitslagen delen ze een plek op het podium, dus beide borden tonen dezelfde volgorde.
- **Foto**: één per vriend per dag, de eerste keer dat jullie elkaar zien, bewaard op de SD-kaart en te zien op de vriendenpagina. De Pokédex markeert ook soorten die een vriend heeft verzorgd (die tellen niet als door jou verzorgd).

**Post (als jullie niet samen zijn)**: na één ontmoeting kennen beide borden elkaars brievenbus. In de lijst **MAATJES** staat bij een
vriend aan wie je kunt schrijven "Bezoek, kaart, cadeau"; staat er "Ontmoet elkaar eerst" (bijvoorbeeld bij een vriend van
voordat er post was), dan is eerst nog één keer **ONTMOET** nodig. Tik op de vriend en kies:

- **BEZOEK**: je maatje gaat naar hun scherm. Hun bord laat zien wiens Pokémon op bezoek kwam, en je
  maatje blijft daar 3 minuten. Je hebt een maatje nodig (geen ei), en je kunt elke vriend tot 3 keer per dag bezoeken.
- **POSTKAART**: kies een postbode (je maatje of een Pokémon uit je wei; die brengt alleen de kaart en
  verlaat je wei niet), daarna een van 12 zinnetjes en een van 8 plaatjes. De zinnetjes: Hallo! · Ik mis je! ·
  Kom je spelen? · Tot morgen! · Goedemorgen! · Slaap lekker! · Dank je wel! · Je kunt het! ·
  Gefeliciteerd! · Wat een fijne dag! · Ik won met schaken! · Pokémon geëvolueerd!
- **CADEAU**: kies een postbode en dan iets uit de tas. Het gaat uit je tas zodra je het verstuurt.
- **Uitnodigen**: nodig de Pokémon van je vriend uit om bij jou te blijven voor een hele dag, een logeerpartij of een werkdag (zie hieronder).
- **STEM**: houd de knop ingedrukt en praat, maximaal 10 seconden. Als je loslaat, hoor je het terug: tik op **Stuur**, of op **Opnieuw** om het over te doen. Een postbode brengt het net als een postkaart. Deze regel zie je alleen als het bord van je vriend versie 2026.12.25 of nieuwer heeft en een eigen brievenbus gebruikt (zie hieronder): het gratis ntfy.sh is te klein voor spraak. Beide borden hebben een microSD-kaart nodig.

Het bord vraagt het eerst voordat er iets weggaat, en zegt daarna "Verstuurd! Komt na het bijwerken aan". Beide borden hebben wifi nodig. Post
gaat weg en komt binnen bij het volgende bijwerken: elke 15 minuten op USB, samen met het weer op de batterij, of eerder met
**BIJWERKEN** onderaan de vriendenpagina. Op de regel van de vriend zie je hoeveel postkaarten en cadeaus
nog onderweg zijn; wachten er te veel, dan vraagt het bord je even te wachten.

Op het bord van de vriend loopt de postbode het hoofdscherm op en wacht met een envelop of een cadeaudoos tot
iemand erop tikt ("Tik op de post"). Hij laat de postkaart of het cadeau zien, blijft 3 minuten en gaat weer; een cadeau gaat
in de tas. Postkaarten en cadeaus worden elke 4 uur opnieuw verstuurd tot het bord van de vriend ze bevestigt; een bezoek wordt
maar één keer verstuurd. Een cadeau dat binnen 14 dagen niet bevestigd is, komt terug in je tas ("Een cadeau zit weer in je
tas"). Je kunt tot 4 vrienden hebben. Ontmoeten en post **geven geen punten**.

**Uitnodigen (langer logeren)**: tik op **Uitnodigen** op de pagina van de vriend en kies een van de drie logeervormen. Elke vorm
kan alleen op bepaalde uren verstuurd worden (daarbuiten staat er "Vanaf 7:00"), en de knop laat zien wanneer de gast
naar huis gaat. Tijden worden naar boven afgerond op het volgende hele uur.

| Logeren | Uitnodigen tussen | Vriend antwoordt vóór | Gaat naar huis |
| --- | --- | --- | --- |
| Een hele dag | 7:00 en 20:00 | 12 uur later | 24 uur na het ja |
| Een logeerpartij | 12:00 en 21:30 | 22:00 | 9:00 de volgende ochtend |
| Een werkdag | 6:00 en 14:00 | 15:00 | 17:00, of 2 uur na het ja als dat later is |

De uitnodiging reist net als een postkaart. Op het bord van de vriend brengt een postbode hem ("<vriend> nodigt je
Pokémon uit!"); de vriend tikt op **Kies er 1** en kiest wie er gaat (het eigen maatje of een Pokémon uit de wei), of op **Andere keer**.
Pokémon op schattenjacht kunnen niet mee. Gaat het maatje, dan vraagt het bord om een nieuw (**Kies een nieuw
maatje**), dus in de wei moet nog een Pokémon zijn om zijn plaats in te nemen. Zolang hij weg is, blijft hij in zijn eigen wei staan
(tik je erop, dan staat er "<Pokémon> is bij <vriend>") en kan hij niet geruild worden. Als het logeren voorbij is, komt hij thuis in de
wei, loopt het hoofdscherm op en zegt "Ik ben terug!" en wat hij gedaan heeft.

Bij jou komt de gast aan bij het volgende bijwerken ("<vriend> laat <Pokémon> hier logeren!") en wandelt met je maatje over het
hoofdscherm. Tik erop om samen te spelen: een balspel bij een hele dag (tik op de bal om te schoppen),
een muurtje bouwen bij een werkdag (tik op de stapel stenen), en bij een logeerpartij vanaf 19:00 twee bedjes bij een
lamp (tik op de lamp); eerder op de dag spelen ze met de bal, en als je maatje slaapt, gaan ze ook naar
bed. Spelen met een gast maakt je maatje één keer per dag blij, maar geeft geen punten. Als de tijd om is, zegt hij
"Dag!" en gaat naar huis, en op zijn eigen bord vertelt hij hoe het ging: de gemaakte goals, de gemetselde stenen of de
bedjes.

Eén uitnodiging tegelijk: geen nieuwe zolang er een op antwoord wacht of er een gast logeert, en 24 uur tussen
uitnodigingen. Zegt de vriend **Andere keer** of antwoordt hij niet op tijd, dan kun je meteen opnieuw uitnodigen. Om
uit te nodigen heb je een maatje nodig (geen ei, niet op schattenjacht). Er wisselt niets van eigenaar: de gast is alleen
op bezoek en gaat altijd terug naar zijn eigen wei. Beide borden hebben deze firmware nodig (2026.12.04 of nieuwer).

Post gaat via een brievenbus op internet, standaard [ntfy.sh](https://ntfy.sh) (gratis, geen account). Alles is
versleuteld en ondertekend met de sleutel die gemaakt werd toen de twee borden koppelden, dus de brievenbus ziet alleen ruis. Wil je een
eigen brievenbus, zet dan de gratis Cloudflare Worker uit [`tools/mailbox-worker`](tools/mailbox-worker/README.md) online en
vul `MAILBOX_URL` en `MAILBOX_KEY` in in `config_private.h`. Vrienden horen bij de spelopslag, niet bij het bord: zet je
spelopslag op een ander bord en je vrienden kennen hem nog steeds.

<table><tr><td align="center"><img src="docs/screenshots/en/friends.png" width="220" alt="Maatjes"><br>Maatjes</td><td align="center"><img src="docs/screenshots/en/friends_meet.png" width="220" alt="Ontmoet"><br>Ontmoet</td><td align="center"><img src="docs/screenshots/en/friends_menu.png" width="220" alt="Een vriend vlakbij"><br>Een vriend vlakbij</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_play.png" width="220" alt="Samen spelen"><br>Samen spelen</td><td align="center"><img src="docs/screenshots/en/friends_mail.png" width="220" alt="De postbode komt"><br>De postbode komt</td><td align="center"><img src="docs/screenshots/en/friends_card.png" width="220" alt="Postkaart"><br>Postkaart</td></tr></table>

### Mega-evolutie

Gebruik een **Mega-steen** uit de tas: de 41 soorten met Mega-sprites in PMD
SpriteCollab (Charizard X, Mewtwo Y, Gengar, Lucario, Rayquaza...) Mega-evolueren
24 uur lang en worden daarna weer normaal. Ze blijven Mega in de wei en als je
ze daar kiest voor je Gym-team. Heeft je maatje geen Mega-vorm, dan is de steen
grijs in de tas en kun je er niet op tikken. De sprites staan als `mons/mNNN.bin` op de SD (`tools/pack_pmd.py mega`).
Sommige Mega's uit de games, zoals Blastoise of Charizard Y, zitten er nog niet in omdat
er geen sprites voor zijn; de gids op de website laat zien welke er wel zijn.

### Stappen via een iPhone

Het board kan de stappen van de dag uit de Gezondheid-app van de iPhone halen (handig als het
board thuis blijft). Het moet op de wifi thuis zitten, aan de stroom of wakker op de batterij
(scherm aan: druk eerst op PWR; zodra het scherm vanzelf uitgaat, gaat het offline om de
batterij te sparen); de telefoon op hetzelfde netwerk. De code staat op de cijferpagina (OPTIES → CIJFERS → "Code
stappenteller").

In de app **Shortcuts**: Automation → New Automation → **Time of Day** (bijvoorbeeld
9:00 PM, dagelijks) → Run Immediately, met deze acties:

1. **Find Health Samples** waarbij Type **Steps** is en Start Date **Today**.
2. **Calculate Statistics**: **Sum** van de Health Samples.
3. **Get Contents of URL**: `http://tamapoke.local/steps?n=` + de Sum + `&k=` + je code.

De eerste keer vraagt iOS om toegang tot het lokale netwerk: sta dat toe. Gezondheidsgegevens zijn
afgeschermd zolang de telefoon vergrendeld is, dus kies een tijd waarop hij meestal gebruikt wordt (of
start de opdracht met de hand). Het board houdt het hoogste getal aan van de telefoon en
zijn eigen telling, dus niets telt dubbel.

### Hockeytraining via een iPhone

Een tweede opdracht stuurt minuten hockeytraining door (op een SuperDeker of iets
anders): **1 punt per 5 minuten, tot 6 per dag**. Meerdere sessies op een dag tellen op,
het hoofdscherm toont de minuten en punten van vandaag, en het puntenboek heeft een
regel "Hockey". Zet hem op de telefoon van een ouder, zodat de punten eerlijk blijven.

In de app **Shortcuts** maak je een nieuwe opdracht met:

1. **Ask for Input**: type **Number**, vraag "Hoeveel minuten hockeytraining?".
2. **Get Contents of URL**: `http://tamapoke.local/hockey?min=` + Provided Input + `&k=` + je code (dezelfde als voor de stappen).
3. **Show Result** (optioneel): het board antwoordt `{"ok":true,"min":15}`.

Dezelfde voorwaarden als bij de stappen: board aan de stroom of wakker, telefoon op de wifi thuis.

### Beloningen via de iPhone van een ouder

Met een derde opdracht kan een ouder punten geven voor van alles (klusjes, lezen,
een fijne dag): **0 tot 100 punten per keer, zonder daglimiet**. Het board wordt wakker en
toont "BELONING" met de punten, en het puntenboek heeft een regel "Beloning". Zet hem op
de telefoon van een ouder.

In de app **Shortcuts** maak je een nieuwe opdracht met:

1. **Ask for Input**: type **Number**, vraag "Hoeveel punten? (1-10)".
2. **Get Contents of URL**: `http://tamapoke.local/reward?pts=` + Provided Input + `&k=` + je code (dezelfde als voor de stappen).
3. **Show Result** (optioneel): het board antwoordt `{"ok":true,"pts":5}`.

Dezelfde voorwaarden als bij de stappen: board aan de stroom of wakker, telefoon op dezelfde wifi als het board.

### Speeltimer voor ouders

Een ouder kan kiezen hoelang er gespeeld wordt en hoelang het board daarna rust. Veeg omlaag naar
de opties en tik op het **hangslotje**:

1. Kies de eerste keer een oudercode van 4 cijfers en voer hem twee keer in. Het mag niet de code van de stappenteller zijn, want die kunnen kinderen op de cijferpagina zien.
2. Kies **Spelen** (tot 4 uur, of **Nu rusten**) en **Rust** (van 5 minuten tot 12 uur) en tik dan op **START**.

Het board waarschuwt als er nog 5 minuten en nog 1 minuut over zijn. Daarna gaat het op slot: het scherm toont je
slapende maatje en hoelang het duurt tot je weer kunt spelen. Alleen het hangslotje onderaan werkt dan nog,
om de rust met de code eerder te stoppen. Intussen wordt er voor je maatje gezorgd. Is een ruil,
een Gym-ronde met een vriend of iets anders nog bezig, dan wacht de rust maximaal 3 minuten tot dat klaar is.

Het board opnieuw starten of de klok verzetten maakt de rust niet korter. Na 5 foute codes achter elkaar
moet je een minuut wachten.

Het werkt ook vanaf een telefoon, zodra de code op het board is gekozen (dezelfde voorwaarden als bij de stappen):

- `http://tamapoke.local/timer?play=30&rest=60&k=` + de oudercode: 30 minuten spelen, dan 60 minuten rust. Met `play=0` begint de rust meteen.
- `http://tamapoke.local/timer?off=1&k=` + de oudercode: zet de timer uit.

Code vergeten? Sluit het board aan op een computer, open een seriële console op 115200 baud en stuur
`TIMER CLEAR`. Dat wist de timer en de code; je spel blijft bewaard.

<table><tr><td align="center"><img src="docs/screenshots/en/play_timer.png" width="220" alt="Speeltijd"><br>Speeltijd</td><td align="center"><img src="docs/screenshots/en/rest_time.png" width="220" alt="Rusttijd"><br>Rusttijd</td></tr></table>

### Wereld en stroom

- Weer van Open-Meteo: elk uur aan de stroom, elke 3 uur op de batterij
  (niet tussen 00:00 en 06:00). Regen, sneeuw, mist en onweer zie je op het scherm en
  ze beïnvloeden de stemming per type; zonsopkomst en zonsondergang bepalen dag en nacht.
- Seizoenen, feestdagen (Nieuwjaar, maannieuwjaar, Lantaarnfeest, Valentijnsdag,
  Pasen, Moeder- en Vaderdag, Drakenbootfeest, Canada Day, Maanfeest,
  Thanksgiving, Halloween, Kerstmis) en een verjaardag (in te stellen via serieel met
  `BDAY month day`).
- **Standby-klok:** staat het board aan de stroom en is het 90 seconden niet aangeraakt, dan toont het scherm
  een grote klok met de datum en het weer.
- De tijd komt van NTP bij het opstarten en daarna elk uur.

<table><tr><td align="center"><img src="docs/screenshots/en/scene_snow_night.png" width="220" alt="Sneeuwnacht"><br>Sneeuwnacht</td><td align="center"><img src="docs/screenshots/en/scene_christmas.png" width="220" alt="Kerstmis"><br>Kerstmis</td><td align="center"><img src="docs/screenshots/en/scene_halloween.png" width="220" alt="Halloween"><br>Halloween</td></tr></table>

### Stack-chan / xiaozhi (optioneel)

Het board praat niet rechtstreeks met de robot of met het taalmodel: een
Stack-chan (of een ander xiaozhi-apparaat) draait op de xiaozhi-spraakdienst,
en xiaozhi geeft elke agent een MCP-endpoint waar externe tools mee kunnen verbinden. Kopieer
het van de MCP-pagina in de app van de assistent (het ziet eruit als
`wss://api.xiaozhi.me/mcp/?token=...`) naar **Stack-chan-spraakbesturing** op de
wifi-pagina. Welk model de agent gebruikt (Qwen, DeepSeek...) maakt niet uit.

Met dat endpoint opgeslagen en USB-stroom blijft het board online als
MCP-server. Een xiaozhi-agent (bijvoorbeeld op een Stack-chan) kan dan de
status van het huisdier bekijken en het eten geven, ermee spelen, het in bad doen, naar bed brengen of wekken,
een snoepje of medicijn geven, schaakpunten en Pokédex-voortgang melden, goedkope
spullen kopen en de wei opsommen.

## Ontwikkeling

```bash
./test/run_tests.sh            # host tests (C++)
python3 test/test_tools.py     # sketch and tool checks
python3 tools/test_i18n_formats.py
```

- Chinees, Japans en Koreaans lettertype: `tools/make_zh_font.py` bouwt `zhfont.h`
  uit de WenQuanYi BDF-bestanden in de U8g2-repository (`tools/font/bdf`), met
  alleen de tekens die echt getekend worden. Draai het opnieuw na het toevoegen van Chinese,
  Japanse of Koreaanse tekst.
- Russisch lettertype: `tools/make_cyr_font.py` bouwt `cyrfont.h` uit het 5x8
  Cyrillische lettertype van de U8g2 Arduino-bibliotheek (`src/clib/u8g2_fonts.c`), met een
  vierkante punt in plaats van de kruisvormige.
- Regioplaatjes: `tools/make_regions.py` bouwt `regions.h` en de achtergronden `bgN.bin`
  uit `tools/assets/regions_source.png`.
- Pokédex-gegevens: gemaakt met PokéAPI (`tools/gen_dex*.py`).
- Seriële console op 115200 baud om te debuggen, bijvoorbeeld `HEALTH`, `STATS`,
  `SHOT` (schermafdruk), `WX`, `SYNC`.
- Voor het publiceren zoekt `tools/privacy_check.py` in alles wat geüpload zou worden naar
  de waarden uit `config_private.h` en een optionele lokale `.privacy_denylist`.
  Het kan draaien als `pre-push`-hook.
- Website: `website/` is een statische Next.js-site (`npm ci && npm run build`, uitvoer
  in `website/out`). De Website-workflow publiceert hem op GitHub Pages samen
  met de installer (`web/`). Het toernooi daar gebruikt een port van `sport.h`: draai na
  het wijzigen van `sport.h` `bash website/scripts/check-sport.sh` om de twee te vergelijken.
- CI draait niet bij wijzigingen die alleen `website/`, `web/`, `docs/` of
  Markdown-bestanden raken.

## Met dank aan

- Origineel project: [socquique/TamaPoke](https://github.com/socquique/TamaPoke)
  door Quique Tortosa en bijdragers.
- Sprites: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
  (CC BY-NC 4.0; vermelding per sprite in de `tracker.json`).
- Gegevens en namen van soorten: [PokéAPI](https://pokeapi.co).
- Chinees, Japans en Koreaans lettertype: WenQuanYi Bitmap Song, uit de
  [U8g2](https://github.com/olikraus/u8g2)-repository.
- Russisch lettertype: X11 misc-fixed 5x8 (publiek domein), uit U8g2.
- Badgenamen in andere talen: WikiDex, Poképédia, PokéWiki, Pokémon Central
  Wiki, de Koreaanse Pokémon Wiki (Fandom) en Bulbapedia.
- Weergegevens van [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0).
- Schaakgegevens uit de [chess.com Published-Data API](https://www.chess.com/news/view/published-data-api).
- Bibliotheken: Arduino_GFX (moononournation), SensorLib en XPowersLib (Lewis
  He), U8g2 (olikraus), ArduinoJson (Benoît Blanchon), WebSockets (Markus
  Sattler).
- Regiolandschappen: met AI gemaakt voor dit project.

## Licentie

- Code: CC BY-NC-ND 4.0 vanaf 21 december 2026, zie [LICENSE](LICENSE).
  Alleen voor persoonlijk gebruik: je mag het bouwen, ermee spelen en ongewijzigde kopieën
  gratis weggeven. Je mag het niet verkopen, geen borden of kits verkopen waarop het draait, geen geld vragen om
  het te installeren en geen gewijzigde versies delen. Eerder gepubliceerde kopieën houden hun
  licentie (MIT tot 28 november 2026, CC BY-NC-SA 4.0 tot versie
  2026.12.20). De regels die nog uit het oorspronkelijke project v1.18 (met MIT-licentie) komen, blijven
  MIT.
- Sprites (`tools/sdcard/mons`): CC BY-NC 4.0, van PMD SpriteCollab. Gebruik ze
  niet commercieel.
- De 3D-behuizing van het oorspronkelijke project op MakerWorld: CC BY-NC-SA. Het 3D-model op de website
  (`website/public/models/tamapoke_case.glb`) is daarvan gemaakt, onder dezelfde
  licentie; zie [website/case3d](website/case3d/README.md).
- De namen en personages van Pokémon zijn van hun eigenaren.
