<div align="center">

<img src="docs/banner.png" alt="TamaPoke on the round screen: standby clock, pet card, the yard (main screen), Pokédex region cover and shop" width="100%">

# TamaPoke with Chess

A gentle Pokémon pet that lives on real **chess.com** games.<br>
Play chess, earn points, and spend them on candy, eggs and potions for a companion that grows up over days<br>
in a little pixel yard, with friends from its farm, eggs that hatch in their own time and a new place to visit every morning.

[![chess.com](https://img.shields.io/badge/chess.com-games%20%E2%86%92%20points-81B64C?logo=chessdotcom&logoColor=white)](#why-this-project)
[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://mu-muu.github.io/TamaPoke/web/)
[![Pokémon](https://img.shields.io/badge/Pok%C3%A9mon-1025-FFCB05)](#by-the-numbers)
[![Animation frames](https://img.shields.io/badge/animation%20frames-97%2C162-8E6BD8)](#by-the-numbers)
[![Board](https://img.shields.io/badge/board-ESP32--S3%20AMOLED%201.75-E7352C?logo=espressif&logoColor=white)](#hardware)
[![UI](https://img.shields.io/badge/UI-11%20languages-4C9BE8)](README.zh-CN.md)

**[chess.com points](#why-this-project)** · **[By the numbers](#by-the-numbers)** · **[What's different](#whats-different-from-upstream)** · **[Hardware](#hardware)** · **[Case](#3d-printed-case)** · **[Build and flash](#build-and-flash)** · **[How to play](#how-to-play)**

**English** · [简体中文](README.zh-CN.md) · [Español](README.es.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Português](README.pt.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Nederlands](README.nl.md)

<a href="https://mu-muu.github.io/TamaPoke/#build"><img src="docs/demo.gif" alt="The real board in its case on a desk: a snowy Christmas evening in the yard, and the pet gets a snack" width="360"></a>

</div>

**[Website](https://mu-muu.github.io/TamaPoke/)**: hatch an egg, try a chess puzzle and run a race in your browser, and watch a [clip of the real board](https://mu-muu.github.io/TamaPoke/#build). New to the game? Read the **[player's guide](https://mu-muu.github.io/TamaPoke/guide/)**.

**[Install it from your browser](https://mu-muu.github.io/TamaPoke/web/)** (Chrome or Edge on a computer, no Arduino needed).

A Pokémon virtual pet for the **Waveshare ESP32-S3-Touch-AMOLED-1.75** (round
466×466 AMOLED with touch). It started from
[socquique/TamaPoke](https://github.com/socquique/TamaPoke) v1.18 and has been
developed on its own since, as a slower, gentler life sim: all **1025** species, a UI in **eleven
languages**, no battles, and a pet that grows up over days in a yard of its
own, where friends from its farm come to play, eggs hatch and trips start.

> [!IMPORTANT]
> **Personal use only.** You may build it and play with it yourself. Selling
> it, selling boards or kits that run it, charging to install it, and sharing
> changed versions are not allowed. The code is CC BY-NC-ND 4.0; the sprites come
> from PMD SpriteCollab (CC BY-NC 4.0). Pokémon is © Nintendo / Creatures /
> GAME FREAK / The Pokémon Company; this project isn't affiliated with or
> endorsed by them. See [Credits](#credits) and [License](#license).

## By the numbers

| | |
|---|---|
| **1,025** | Pokémon in the Pokédex, from nine regions. 983 of them are animated and can be raised. |
| **97,162** | animation frames in 16,098 animations: walking, sleeping, eating, hopping… All drawn by the artists of [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab). |
| **973 + 41** | shiny forms and Mega forms |
| **201** | places to travel to, on original pixel-art maps. Dusk, night, rain and winter give them 1,275 different looks. |
| **72** | gyms, plus an Elite Four and a Champion in each of the nine regions |
| **11** | sports events, 13 holidays and 15 medals |
| **11** | languages, with 696 on-screen texts in each |
| **1,324** | automated tests that check the game's rules |

Counted by script from the files of version 2026.12.29. The other 42 Pokémon have no
animated sprites yet: they only have a number and a name in the Pokédex.

## Why this project

I made this for my daughter. She loves chess, but like any kid she sometimes
loses the drive to practise. So this pet lives on chess: the games she plays on
chess.com turn into points, and the points buy candy, potions, eggs and
accessories for her companion.

**Play on chess.com → the board syncs every night → points buy candy, eggs and
potions → the next morning the pet cheers about yesterday's games.**

- Only real games count: games with 10+ minutes of base time, or daily games.
  Blitz, bullet and games against bots don't. A win gives 10 points, a draw 7
  and a loss 5 (a lost game teaches as much as a won one), and new personal
  bests (rating, tactics, Puzzle Rush) give bonuses, so practice pays off.
- Everything else gives only a trickle of points (steps, a small farm
  harvest), so chess stays the main way to earn.
- Basic care (food, play, bath, sleep) is always free. Skipping chess never
  hurts the pet; playing just makes its life richer.
- The board syncs once a night, and the next day the pet cheers about
  yesterday's games ("You won 3 games!").
- It only reads chess.com's public data for one username (the
  [Published-Data API](https://www.chess.com/news/view/published-data-api)):
  no login, no password, and nothing is ever posted to chess.com.
- The username goes on the board's Wi-Fi setup page (see [Wi-Fi](#wi-fi)),
  so the web installer build earns chess points too. If you build the firmware
  yourself you can also set a default in `config_private.h` (see
  [Personal settings](#personal-settings)).

## What's different from upstream

| | Upstream v1.18 | TamaPoke with Chess |
|---|---|---|
| Species | Gen 1 (151) | Gen 1-9 (1025), one Pokédex page per region |
| Languages | 8 | 11: English, Simplified Chinese, Spanish, French, German, Italian, Portuguese, Japanese, Korean, with the official Pokémon, gym leader and badge names of each, plus Russian and Dutch (with the English names) |
| Growing up | +1 level per hour, evolution by level, battle stats, ball minigame | evolution by age with levels that match it, a day of Mega Evolution, natures, sickness, abilities, no battles |
| Tournament | — | eleven events against two random Pokémon (track, pool, jumps, weights, climbing, diving, skating, torch run, trail run), played by stats and type, no fighting |
| Gyms | — | 8 gyms per region (72), 3-on-3 team events against the leaders and their anime Pokémon, badges, Elite Four and Champion |
| Fun | — | orchard, fishing, mining and treasure hunts by type; cost chess points, give fruits that raise training, eggs and Mega Stone shards |
| Friends | — | put two boards side by side to become friends: play together, gifts, trading farm Pokémon, photos, races and gyms together; when apart, visits, postcards, gifts, voice messages (with your own mailbox) and invites to stay for a whole day, a sleepover or a work day (all encrypted) |
| On its own | — | behaviour planner, speech bubbles, self-care when plugged in |
| Collection | Pokédex gallery, streak, bond, medals | adds farm, album, stats page, accessories |
| Points | — | chess.com games, steps (also from an iPhone), hockey practice, region rewards → shop and fun |
| Main screen | biome and time-of-day backgrounds | a pixel yard seen from above (the old close-up view is still in settings) |
| Yard life | — | three farm friends at home with 29 scenes together, timed eggs, travel to 201 original places, a map book with stamps and postcards |
| World | — | real weather, sunrise/sunset, seasons, holidays, region landscapes |
| Parents | — | a play timer: play for a while, then the board locks for a rest; only the parent code ends it early |
| Extras | battery, dimming, web installer | adds standby clock, NTP time, SD backup (daily or on demand), optional Stack-chan control |

## Hardware

- [ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  (Standard or -G; upstream notes that the "-B" version comes in a case that
  doesn't fit, and the "1.75C" is a different board).
- A microSD card (FAT32) for the sprites, travel maps, farm, album and backups.
- Optional: a 3.7 V LiPo with an MX1.25 plug (check polarity), and a small
  speaker on the MX1.25 speaker connector.
- Optional: the 3D-printed Poké Ball case from upstream
  ([MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)),
  with 3 M2×4 mm screws and 4 disc magnets (6×2 mm). See
  [3D-printed case](#3d-printed-case).

### 3D-printed case

The case is upstream's Poké Ball on
[MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi),
a remix of [“Pokeball” by yoyothechicken](https://makerworld.com/es/models/839922-pokeball).
The board sits in the red top half with the screen tilted toward you; the
optional battery and speaker go in the white bottom half. The print files and
print settings are on the MakerWorld page. Its firmware steps are for the
original project: for this one, use the [web installer](#web-installer).

Besides the printed parts (two halves, a hinge ring, the power-button cover, the
button and the 4 alignment pins), you need:

- 3 M2×4 mm screws and a small Phillips screwdriver
- 4 disc magnets, 6×2 mm
- a little glue for the button
- optional: a LiPo of about 42 × 25.5 × 11 mm and a speaker of about
  30.5 × 20.5 × 6.7 mm (the sizes the MakerWorld page gives); a straight USB-C
  cable charges it through the slot in the side, without opening the ball

Putting it together:

1. **Flash and prepare the SD card first**, while the board is easy to reach
   (see [Build and flash](#build-and-flash)).
2. **Board:** lay it in the top half with the screen facing out through the
   window and fix it with the 3 M2×4 mm screws. Tighten only until the board
   no longer wobbles. Seat it gently: never bend or pull the screen's flex
   cable, or the panel can die.
3. **Power button** (only on the "external power button" print): fit the
   printed cover over the board's PWR button.
4. **Battery and speaker** (optional): put them in their pockets in the bottom
   half and plug them into the board's BAT and SPK connectors.
5. **Alignment pins:** push the 4 pins into the holes in the rim, the two 8 mm
   ones at the back and the two 6 mm ones at the front.
6. **Magnets:** press the 4 magnets into their recesses. Check that the two
   halves attract before you glue anything.
7. **Hinge:** clip each half onto the hinge ring. The print-in-place ring is the
   easy one; if it doesn't turn freely, print the other ring and push a short
   piece of 1.75 mm filament through it as the hinge pin. The ball now opens
   like a clamshell and the magnets keep it shut.
8. **Button:** push the inner button into the outer one and glue it onto one of
   the halves.

## Build and flash

The easiest way is the [web installer](#web-installer): a browser is all you
need. To build the firmware yourself, see [Build with Arduino](#build-with-arduino).

### Web installer

1. On a computer, open the [web installer](https://mu-muu.github.io/TamaPoke/web/)
   in **Chrome** or **Edge** (other browsers can't talk to USB devices).
2. Plug the board in with a USB-C cable, press **Install TamaPoke** and pick the
   board's port. It takes about a minute.
3. **Erase device:** tick it only on a new board or one that ran other
   firmware. **When updating, leave it unticked:** the installer then only
   writes the program, so your pet, points, friends and Wi-Fi stay. Ticking it
   wipes the board, pet included.
4. No port shows up? Try another cable (some only charge), or hold **BOOT**
   while plugging it in.
5. **SD card:** press **Download the SD files** on the same page (or get
   `tamapoke-sd.zip` from the
   [latest release](https://github.com/Mu-Muu/TamaPoke/releases/latest)),
   unzip it, copy the `mons` folder to the root of a FAT32 microSD card, put
   the card in the board and restart it. See [SD card](#sd-card).
6. **Wi-Fi:** swipe down to settings and tap **Wi-Fi** (see [Wi-Fi](#wi-fi)).

The installer build has neutral settings: an English UI (change the language in
settings), time and weather for wherever your internet connection is (found
once the board is online) or for a city you enter on the Wi-Fi page, and
chess.com points once you enter a username on that same page.

### Build with Arduino

Arduino core **esp32 3.3.x** (tested with 3.3.10) and these libraries
(tested versions):

| Library | Version | Used for |
|---|---|---|
| GFX Library for Arduino | 1.6.9 | CO5300 display over QSPI, framebuffer in PSRAM |
| SensorLib | 0.5.1 | CST9217 touch, PCF85063 RTC, QMI8658 IMU |
| XPowersLib | 0.3.3 | AXP2101 power management and PWR button |
| U8g2 | 2.36.19 | font support |
| ArduinoJson | 7.4.3 | chess.com, Open-Meteo, MCP |
| WebSockets (Markus Sattler) | 2.7.2 | Stack-chan / xiaozhi MCP |

Board settings: **ESP32S3 Dev Module**, Flash **16MB**, PSRAM **OPI**,
partition **16M Flash (3MB APP/9.9MB FATFS)**, USB CDC On Boot **Enabled**.

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" --output-dir build .
arduino-cli upload --fqbn "$FQBN" -p /dev/cu.usbmodemXXXX --input-dir build .
```

The first 76 travel maps are one more file, [`web/firmware/places.bin`](web/firmware/places.bin), written once to
the `ffat` partition (a firmware update leaves it there; the web installer writes it too). The maps of all
201 places are on the [SD card](#sd-card). To write the file:

```bash
esptool --chip esp32s3 --port /dev/cu.usbmodemXXXX write-flash 0x610000 places.bin
```

### Personal settings

Owner name, chess.com username, weather coordinates and time zone go in
`config_private.h`, which is git-ignored (a city or username entered on the
Wi-Fi page takes priority). Copy
[`config_private.example.h`](config_private.example.h) to `config_private.h`
and fill it in. Without it the firmware builds with neutral example values from
[`config.h`](config.h) (location found from the connection, chess.com username
only from the Wi-Fi page).

| Setting | What it does |
|---|---|
| `OWNER_NAME` | name used in a few lines ("I love you, …!", birthday); 16 bytes max |
| `CHESS_USER` | default chess.com username; one entered on the Wi-Fi page takes priority; empty = only from the Wi-Fi page |
| `WX_LAT`, `WX_LON`, `WX_TZ` | weather location and IANA time zone (`/` written as `%2F`); without them (and without a city on the Wi-Fi page) the board finds its location from the internet connection |
| `LOCAL_TZ` | POSIX time zone string for NTP |
| `TZ_STD_OFFSET_H`, `TZ_DST_NA` | standard UTC offset in hours, and whether the US/Canada DST rule applies (not used when the place comes from the Wi-Fi page or the connection: then the clock takes that place's current offset from Open-Meteo, daylight saving included) |
| `MAILBOX_URL`, `MAILBOX_KEY` | mailbox for mail with friends; ntfy.sh by default, nothing to set. For your own Cloudflare Worker, its address and key (see "Friends" below) |

### SD card

Download `tamapoke-sd.zip` from the
[latest release](https://github.com/Mu-Muu/TamaPoke/releases/latest), unzip it and copy its `mons`
folder to the root of the card, so the files end up in `/mons/` (about 320 MB: sprites, shiny sprites,
Pokédex thumbnails, the 9 region landscapes and the travel maps). The folder
[`tools/sdcard/mons`](tools/sdcard/mons) in this repository has the same pictures, but not the
7 travel map files. `python3 tools/send_sd.py` can also send files over USB, but that is slow for the full set.

**Already playing? Add the new travel maps** without starting over. Update the program first
(step 3 above, with "Erase device" unticked). Then pick one way:

- **With the cable:** leave the card in the board, open the
  [web installer](https://mu-muu.github.io/TamaPoke/web/) and press **Send the new maps**. It takes about a minute and the
  screen stands still meanwhile. No restart needed. If it is interrupted, press the button again: it
  carries on with what is missing.
- **With a card reader:** download `tamapoke-maps.zip` from the
  [latest release](https://github.com/Mu-Muu/TamaPoke/releases/latest) and unzip it. Turn the board
  off, take the card out and copy the 7 files **into** the card's `mons` folder. Don't replace the
  folder: the Pokémon pictures are in it. Put the card back and turn the board on.

**The card must be FAT32.** If the board can't read it, it carries on without the
card and leaves it untouched: format it as FAT32 on a computer (this deletes everything on the card),
copy the files again and restart.

**If the screen says Check the SD card while you play,** the board couldn't read the travel maps. Push the
card in properly: the board tries again by itself and carries on. If it says **Insert SD card, restart**, put
your card in and restart the board.

### Wi-Fi

On the settings page tap **Wi-Fi**. The board opens an access point called
`TamaPoke`; join it with a phone and open `192.168.4.1` (the page is in the
board's language). Enter up to three networks (for example home, school and a
phone hotspot: the board joins the strongest one it can see; 2.4 GHz only, so
on an iPhone hotspot turn on Maximize Compatibility; public Wi-Fi with a sign-in page,
as in airports and hotels, won't work because the board can't accept it, so use a phone
hotspot there), and optionally
your city and your chess.com username. The city sets the clock's time zone
(with daylight saving) and the weather; if several places share the name, add
the state or country after a comma (`Springfield, IL`, `Lyon, France`). The
board looks it up on [Open-Meteo](https://open-meteo.com/en/docs/geocoding-api)
the next time it is online, shows "City updated" (or "City not found"), and the
page then shows which place it found. Without a city, a board with no location
of its own in `config_private.h` (like the web installer build) finds it from
its internet connection with [ipapi.co](https://ipapi.co/) once it is online
(that service sees the board's public IP address, as every site it talks to
does). The clock follows the time zone of the phone that saved this page (the
page reads it from the phone's settings), because the internet provider's exit
can be far away, even in another time zone; in that case the weather comes from
the city the phone's time zone is named after (`America/Chicago` → Chicago). On
a VPN or some phone hotspots the place can be wrong, and then a city entered
here takes priority. The **Easy regions** box is for a faster game: a region
opens the next one once any 10 of its Pokémon are registered, instead of every
common and rare one (regions already open stay open if it's turned off). The last field, **Stack-chan voice control**, is only
for a Stack-chan or another xiaozhi voice assistant (see
[Stack-chan / xiaozhi](#stack-chan--xiaozhi-optional)); otherwise leave it
empty. Everything is stored on the board only and never shown again (the page
only marks which networks are saved, and shows the city it found). Leave a field empty to keep what was
saved before, or enter `-` to remove a network (in its name), the city (back to
the default, or to the place found from the connection), the username or the voice control endpoint. After a new username, the next sync
only records that account's current marks.

## How to play

### Screens

The main screen is the **yard**, seen from above: your companion walks all over it, in front of and behind
things, with the friends from its farm, the eggs you put down and a signpost for [travel](#travel). It
follows the light, the weather, the seasons and the holidays. If you only want to look after one
Pokémon, settings switch it to **SCENE**: the old close-up of your companion alone in front of its
region's landscape. While there are eggs in the yard or your companion is travelling, you still see the yard or the travel map,
and the board tells you when SCENE comes back. (Hatching, evolving and farewells always use that close-up.)

From the main screen:

| Gesture | Opens |
|---|---|
| swipe **right** | Pokédex: one cover per region, swipe on to the next region, tap a cover to open its grid (up/down for pages, tap a Pokémon for details) |
| swipe **left** | activities: the farm (album button at the bottom), the tournament, the gyms, fun, friends and the map book |
| swipe **up** | the pet's card: profile, abilities, medals (swipe left/right for pages) |
| swipe **down** | settings: clock (24-hour, or 12-hour with AM/PM), temperature unit (°C/°F), main screen (**YARD**, or **SCENE** for the close-up of your companion alone), battery percentage always in the yard (off at first), sound (high, medium, low or off), Wi-Fi, language, backup (save one now or restore it), stats, screen brightness (three levels), sync chess now, and a padlock for the parents' [play timer](#play-timer-for-parents) |
| tap the **points** at the top | shop (items, eggs, accessories) |
| **long press** the pet | send it to the farm, or release it |

Buttons along the bottom: **Feed** (berry, candy, medicine), **Play**,
**Light** (sleep / wake) and **Bath** (cleans up poops). The ring around each
button shows its need. While your companion is asleep, Feed, Play and Bath turn grey.

Tap your companion to see its name, how it feels and the **battery**. In the yard the top line
only shows the time and your points; the battery appears by itself while charging or below 20%.
To see the percentage all the time, turn on the battery button (**%**) under the clock in settings.
(The SCENE view always shows the battery.)

Touching the pet: tap to pet it, stroke back and forth, double tap to make it
hop, poke the head or belly, tickle it (too much and it gets annoyed), drag it
to walk, draw a circle to spin it. Tilting the board makes it walk downhill,
laying it face down puts it to sleep, and a hard shake makes it dizzy.

<table><tr><td align="center"><img src="docs/screenshots/en/tap_pet.png" width="220" alt="Tap your companion: name, mood and battery"><br>Tap your companion: name, mood and battery</td><td align="center"><img src="docs/screenshots/en/sleep.png" width="220" alt="Main screen (asleep at night)"><br>Main screen (asleep at night)</td><td align="center"><img src="docs/screenshots/en/card.png" width="220" alt="Pet card"><br>Pet card</td><td align="center"><img src="docs/screenshots/en/settings.png" width="220" alt="Settings"><br>Settings</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/scene_view.png" width="220" alt="The SCENE view (settings)"><br>The SCENE view (settings)</td><td align="center"><img src="docs/screenshots/en/stats.png" width="220" alt="Stats"><br>Stats</td><td align="center"><img src="docs/screenshots/en/standby.png" width="220" alt="Standby clock"><br>Standby clock</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/activities.png" width="220" alt="Activities (swipe left)"><br>Activities (swipe left)</td></tr></table>

### Care

- Four needs from 0 to 100: food, joy, energy and hygiene. They drop every
  minute while awake and much slower while asleep. Poops lower hygiene.
- A need at 10 or below counts as a **care mistake** (at most one per hour).
  Two or more poops, being overweight, or a need at 20 or below can make it
  **sick**: give medicine, or every 2 hours sick counts as a mistake. If it
  stays sick and awake for 10 minutes it takes a medicine from the bag by
  itself. It never spends your points: with no medicine in the bag it stays
  sick until you give it one.
- If all four needs sit at 0 for an hour, a run-away button appears.
- **Night:** if the light is still on, it falls asleep by itself at 23:00 and
  wakes at 07:00. Turning the screen off with PWR also puts it to sleep, and
  only another press of PWR turns it back on: touches are ignored then, so it
  doesn't wake up in a pocket (if you laid it face down, turning it face up
  works too).
- **On battery:** after 5 minutes with nobody touching it, the screen turns
  off by itself and it goes to sleep, exactly as if you had pressed PWR, so its
  needs barely drop while you are away. Press PWR to wake it. Plugged in, the
  screen stays on and shows the standby clock instead.
- **Self-care:** while plugged in and with nobody touching it for 10 minutes,
  it brings any need below 40 back up to 50, one per minute, and it doesn't
  get sick. It does this silently: no animation, no sound, and the standby
  clock stays on. This doesn't count as your care.
- **Natures** (rolled at hatch, a mint from the shop rolls a new one): easygoing,
  glutton, playful, tidy, lazy. One need drops a little faster and its favourite
  care gives more.

<table><tr><td align="center"><img src="docs/screenshots/en/care_feed.png" width="220" alt="Feeding"><br>Feeding</td><td align="center"><img src="docs/screenshots/en/care_bath.png" width="220" alt="Bath"><br>Bath</td><td align="center"><img src="docs/screenshots/en/care_pat.png" width="220" alt="Head pat"><br>Head pat</td></tr></table>

### Growing up

- Evolution is by **age**, the same for every line: the first at 3 days, the
  second at 5 days. Each care mistake delays it by 2 hours and all needs must
  be at 40 or more. When it's ready, a button lets you evolve or keep the
  current form.
- The **level** follows evolution: in each stage it climbs to the level that
  species evolves at in the games (Bulbasaur 16, Ivysaur 32) right when it is
  due to evolve. In a final form, or while it waits to evolve, it gains a level
  every 4 hours, up to 100. Level medals at 10, 20 and 30.
- In its final form, after **7 days** it asks to retire (you can choose to stay
  together for a while). It then moves to the **farm**, where you can take it
  back any time; the album keeps the page, and you hatch a new egg.
- **Abilities** (0-100, no battles): strength (strength potion) slows energy loss
  by up to 50%, speed (speed potion) slows joy loss by up to 50%, and
  endurance grows by 1 for every 3 hours of good care (screen off counts in the
  daytime; night sleep and lights off pause it) and cuts the chance of
  getting sick by up to 60%. The endurance potion isn't sold: it turns up in the
  grass on the main screen and on Fun treasure hunts, and waits on the harvest
  page of the bag. In the tournament and the gyms each one helps where
  its stats count: strength with Attack, speed with Speed, endurance with HP and
  Defense.

<table><tr><td align="center"><img src="docs/screenshots/en/abilities.png" width="220" alt="Abilities"><br>Abilities</td><td align="center"><img src="docs/screenshots/en/medals.png" width="220" alt="Medals"><br>Medals</td></tr></table>

### Points and shop

You start with 10 points. Basic care is free.

- **chess.com** (once a username is set on the Wi-Fi page or in
  `CHESS_USER`): synced once a day at midnight, on
  the next boot, or with **Sync now**. A game with 10+ minutes base time or a
  daily game gives 10 points for a win, 7 for a draw and 5 for a loss; games
  without a clock (bots) don't count. A new best rapid or daily rating gives 20, each new hundred in rapid
  50, a new tactics or Puzzle Rush best 10. The first sync, and the first after
  changing the username, only records your current marks.
- **Steps** from the accelerometer, also with the screen off (not while the
  board is switched off with a long press): 1 point per 1000 steps (5 a day at
  most), and 10 more the day you reach 10,000. An iPhone can send its own count
  (see [Steps from an iPhone](#steps-from-an-iphone)); the higher of the two counts.
- Completing a region's Pokédex: 200 points, a crown and a shiny legendary egg
  from that region.
- A small daily farm harvest after 07:00.
- **Rewards from home**: a parent's iPhone can give points for anything (chores,
  reading, a good day), as many as the parent likes (see [Rewards from a parent's iPhone](#rewards-from-a-parents-iphone)).

| Item | Points |
|---|---|
| Candy (joy and food, but fattening) | 2 |
| Medicine | 3 |
| Strength potion / speed potion | 5 each |
| Hatch potion (an egg in the yard waits one day less; one a day per egg) | 20 |
| Mega Stone (also from a tournament gold, one a day) | 150 |
| Mint (gives your companion a new random nature) | 50 |
| Shiny charm | 50 |
| Shiny Candy (makes your companion shiny right away) | 500 |
| Common / rare / legendary egg (1 / 3 / 7 days to hatch) | 10 / 50 / 300 |
| Accessories (bow, flower, cap, witch hat, top hat, crown) | 15-80 |

Tap an egg in the bag to put it down in the yard, up to three at a time. The moons
next to it are the days left; days change at 07:00. A ready egg hops and never
spoils: tap it to hatch it. The baby becomes your partner, and the old one plays with
it for a while and then goes to the farm. (With no partner and nobody on the farm, an egg
opens right away with three taps.) The first time you turn the board on each day you
find a common egg.

<table><tr><td align="center"><img src="docs/screenshots/en/yard_eggs.png" width="220" alt="Eggs in the yard"><br>Eggs in the yard</td><td align="center"><img src="docs/screenshots/en/hatch.png" width="220" alt="Hatching"><br>Hatching</td><td align="center"><img src="docs/screenshots/en/hatch_play.png" width="220" alt="The baby meets the old partner"><br>The baby meets the old partner</td></tr></table>

Swipe left in the shop for the bag, then the **harvest** (what you get from [Fun](#fun)), then accessories, then the points book.

Buying asks first (YES / NO), and so does anything in [Fun](#fun) that costs points.

The **points book** is the last page of the shop (or tap the points at the top of the shop): this week
day by day, points earned (green) and spent (orange), where they came from (chess, steps, hockey, rewards from home, other) and
where they went (shop, fun), and last week. Every Monday the main screen shows a short summary of
last week.

<table><tr><td align="center"><img src="docs/screenshots/en/shop.png" width="220" alt="Shop"><br>Shop</td><td align="center"><img src="docs/screenshots/en/bag.png" width="220" alt="Bag"><br>Bag</td><td align="center"><img src="docs/screenshots/en/accessories.png" width="220" alt="Accessories"><br>Accessories</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/shop_confirm.png" width="220" alt="Confirm before buying"><br>Confirm before buying</td><td align="center"><img src="docs/screenshots/en/points_book.png" width="220" alt="Points book"><br>Points book</td></tr></table>

### Surprises in the grass

Now and then a tuft of grass rustles on the ground of the main screen: tap it to
find what's hidden there. One a day (two candies, a medicine, a potion or a
common egg), one a week from Monday (a rare egg, a shiny charm or two potions: endurance plus strength or speed,
with blue sparkles) and one a month (a legendary egg, a Mega Stone or
five hatch potions, with gold sparkles). The most valuable one shows first. They
never give points.

<table><tr><td align="center"><img src="docs/screenshots/en/grass.png" width="220" alt="A rustling clump of grass"><br>A rustling clump of grass</td></tr></table>

### Travel

Tap the **signpost** at the bottom right of the yard to set
off. Every day at 07:00 your companion reaches another of 201 places: towns, beaches,
forests, caves, deserts and snowy peaks, each with a landmark of its own. You only
visit places in the regions you have opened.

- A card tells you where you have arrived. Tap the **landmark** for the place's stamp.
- **Map book:** the sixth row in Activities (swipe left) has a page for each travel region. A red
  dot is a place with its stamp, a white ring one you have visited and a grey dot one still to
  come. A small flag shows where your companion is today, and a cloud covers regions that are not
  open yet. Tap the map for postcards of the places you have visited. Stamps are just for
  collecting: they give no points.
- Each place has its own weather, and the light, seasons and holidays change there too.
  (It never rains in a cave.)
- Your eggs, the daily visitors from the farm, feeding, play and the mail travel along.
- An egg remembers where you put it down: Pokémon that fit that place, and to a lesser
  extent its weather and time of day, are more likely to hatch.
- To go home, tap the **house** button. It takes a day: the board asks first, and you
  are home the next morning at 07:00. Until then you can change your mind.

The maps are original pixel art and live on the [SD card](#sd-card). The first 76 are also
stored on the board itself, so a card without the travel maps still takes you to those.
The last line of the settings page tells you if the card has them all: **Travel maps 6/6**. If one is missing or old, that line names the file:
add the maps again as explained under [SD card](#sd-card).

<table><tr><td align="center"><img src="docs/screenshots/en/travel_arrive.png" width="220" alt="Arriving somewhere new"><br>Arriving somewhere new</td><td align="center"><img src="docs/screenshots/en/travel_map.png" width="220" alt="A travel map and its landmark"><br>A travel map and its landmark</td></tr><tr><td align="center"><img src="docs/screenshots/en/map_book.png" width="220" alt="Map book"><br>Map book</td><td align="center"><img src="docs/screenshots/en/postcard.png" width="220" alt="A postcard with its stamp"><br>A postcard with its stamp</td></tr></table>

### Pokédex, farm and album

- The 9 regions open in order: the next one opens once every common and rare
  species of the previous one has been registered. Eggs only bring species
  from open regions. With **Easy regions** ticked on the Wi-Fi page, any 10
  registered species of a region open the next one; if it's turned off later,
  regions already open stay open.
- The **farm** keeps companions you send there on the SD card. They keep
  growing slowly (at a third of the speed until they are old enough to evolve,
  then at a tenth, and without evolving), come back healthy, and
  sometimes walk across the main screen. Species in the farm don't come out of
  eggs or evolutions. The farm keeps one of each species: if one is already
  there, another of the same species can't go in (you can release it instead).
  Tap the heart on a farm Pokémon's page to make it a favourite: favourites
  come first on the Farm page (the rest follow in Pokédex order) and when you pick
  Pokémon for the gyms and Fun.
- **Friends at home:** in the yard, three farm Pokémon
  take turns to keep your companion company. They are picked every day at 07:00.
  Together they play, share berries and grow vegetables, one step a day. Now and
  then they squabble, but they always make up within a minute, sooner if you tap
  the rain cloud or pet them both. Once they know each other a little, petting the same one three times
  in a row can make the other jealous: pet that one too. The more time they share, the better friends they
  become: tap the visitor to see its hearts. Good friends stand closer, eat
  together and sleep side by side. Friendships are kept on the SD card.
- The **album** keeps one page per companion that has left, with dates, level,
  medals and how it ended.
- A **backup** of the game is written to the SD once a day (Wi-Fi details are
  not included). In settings, open **BACKUP** and tap **SAVE NOW** to save a
  fresh copy. **RESTORE** takes the game back to that backup, companion included.
  Both buttons ask first. If your current companion is not the one in the backup
  (another species, or another Pokémon of the same species) and the farm has none
  of its kind, it goes to the farm first so you keep it.
- **Moving to another board:** Tap **SAVE NOW** on the old board. Flash the new
  board, then put in the old board's SD card (it also holds the farm, the album
  and the friend photos). When the card has a backup, the starter screen shows
  **RESTORE** with its date. Tap it and confirm without picking a starter.
  Then set up Wi-Fi so the clock is right. When the new board looks right,
  erase the old one with the web installer, so two boards don't share one game.

<table><tr><td align="center"><img src="docs/screenshots/en/dex_cover.png" width="220" alt="Region cover"><br>Region cover</td><td align="center"><img src="docs/screenshots/en/dex_locked.png" width="220" alt="Locked region"><br>Locked region</td><td align="center"><img src="docs/screenshots/en/dex_grid.png" width="220" alt="Region grid"><br>Region grid</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/dex_detail.png" width="220" alt="Pokédex entry"><br>Pokédex entry</td><td align="center"><img src="docs/screenshots/en/farm.png" width="220" alt="Farm"><br>Farm</td><td align="center"><img src="docs/screenshots/en/album.png" width="220" alt="Album"><br>Album</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_garden.png" width="220" alt="Friends at home: gardening"><br>Friends at home: gardening</td></tr></table>

### Tournament

Swipe left from the main screen and tap **Tournament**, then pick one of the eleven events. Your
companion competes against two Pokémon drawn at random, each at the event's own
venue. Nobody taps and nobody fights: it plays out by itself.

Who does well depends on what each Pokémon is: its species' stats (each event
weighs them its own way), its genes and training, its evolution stage, Mega
Evolution (+15%) and its type. Rivals get random genes and training, and every
event has a bit of luck, so the strongest doesn't always win.

| Event | What counts | Type bonus | Venue |
|---|---|---|---|
| 100m dash | speed | Electric +15%, Fighting +10% (Rock, Steel -10%) | running track with stands |
| Hurdles | speed and spring | Fighting +15%, Bug +10% (Rock, Steel -10%) | track with hurdles |
| 50m swim | speed and stamina | Water +25%, Ice +10% (Fire, Rock -15%) | pool with lane ropes |
| Long jump | power and speed | Fighting, Flying +15% (Rock, Steel -10%) | run-up, board and sand pit |
| High jump | power | Flying +25%, Psychic +15% (Rock, Steel -15%) | bar and mat |
| Weights | power and steadiness | Fighting +20%, Steel, Rock +15% (Flying, Fairy, Bug -10%) | stage with spotlights |
| Climbing | power and speed | Rock +20%, Ground +15%, Bug +10% (Water, Steel -10%) | climbing wall |
| Diving | technique | Water +20%, Psychic, Flying, Fairy +10% (Fire, Rock -15%) | platform and pool |
| Skating | speed | Ice +25%, Fairy +10% (Fire -15%) | ice rink |
| Torch run | stamina | Fire +25%, Dragon +10% (Water, Ice -10%) | city road |
| Trail run | a bit of everything | Dark, Ghost +15%, Poison, Grass +10% (Steel, Rock -10%) | forest trail with logs |

A gold medal cheers it up and, the first one each day, gives a **Mega Stone**.
Competing tires it a little; it can't take part asleep, sick or very tired.

<table><tr><td align="center"><img src="docs/screenshots/en/tournament_menu.png" width="220" alt="Tournament"><br>Tournament</td><td align="center"><img src="docs/screenshots/en/tournament_race.png" width="220" alt="Torch run"><br>Torch run</td><td align="center"><img src="docs/screenshots/en/tournament_podium.png" width="220" alt="Podium"><br>Podium</td></tr></table>

### Gyms

Swipe left from the main screen and tap **Gyms**. Every region has 8 gyms (72 in
all) with the leaders and badges from the games, and three Pokémon each leader
used in the anime. It's still sport, not battles: each gym picks the three
events that suit its type best, and it's a 3-on-3 team contest.

- Your team is your companion plus two Pokémon you pick from the farm (you need
  at least two there). Before starting you can swap who does which event; the
  leader puts each of theirs where they do best.
- Each event is one against one: win two of the three and the badge is yours.
- Gyms open with their region and go in order: you need the badge of the one
  before. One try per gym per day.
- Each gym is harder than the last: the leaders' Pokémon get better genes and
  more training. A few teams that were far too strong in their own events (Leon's,
  for example) are toned down, so a well-raised farm can win every league.
- Badges 2, 4 and 6 of a region also give a rare egg, badge 8 a legendary egg.
- With all 8 badges the region's **League** opens: the Elite Four and then the
  Champion, one after the other (one try a day). The first win gives a
  legendary egg and a Shiny Charm.

The gym list is also the badge case: swipe left/right to change region.

<table><tr><td align="center"><img src="docs/screenshots/en/gyms_list.png" width="220" alt="Gyms and badges"><br>Gyms and badges</td><td align="center"><img src="docs/screenshots/en/gyms_detail.png" width="220" alt="A gym"><br>A gym</td><td align="center"><img src="docs/screenshots/en/gyms_lineup.png" width="220" alt="Lineup"><br>Lineup</td></tr></table>

### Fun

Swipe left from the main screen and tap **Fun**. There are four activities and
every type has one. Your companion goes if it's the right type (awake, healthy
and not too tired); otherwise you pick one of the right type from the farm, so
collecting different types pays off.

| Activity | Types | Cost | How | What you get |
|---|---|---|---|---|
| Orchard | Grass, Bug, Ground, Poison, Fairy | 8 per plot | 3 plots in real time: plant, water once (ripe in 12 h, 24 h if not watered), harvest | 2-3 fruits |
| Fishing | Water, Ice, Dragon | 5 | cast, then tap when the float dips | fish, pearls, now and then a water-type egg |
| Mining | Rock, Steel, Fighting, Fire | 10 | tap the rock until it breaks | Mega Stone shards (10 make a stone), sometimes a fossil egg |
| Treasure | Normal, Flying, Electric, Psychic, Ghost, Dark | 8 | it sets off for an hour, then you collect | candy, medicine, potions, an accessory, rarely a shiny charm |

Fun **costs points and never gives any**: points still come from chess. Chess
also brings luck the same day: if you played, one more thing from every
activity; if you won, the rare finds are twice as likely.

- **Fruits** raise training: strength fruit, endurance fruit and speed fruit
  +3 each, the gold fruit +3 to all three and full joy. Up to 3 a day per
  Pokémon raise anything (after that they're just a snack). Training helps in
  the tournament and the gyms, and farm Pokémon can eat fruits too (tap one at
  the top of their page in the farm), since gym teammates use their own training.
- **Fish** fills it up, a **pearl** makes it very happy. Fish and fruits are also in the
  **Feed** menu (a second row, when you have some).
- While the companion is out on a treasure hunt, the main screen shows a sign
  with the minutes left.

<table><tr><td align="center"><img src="docs/screenshots/en/fun_list.png" width="220" alt="Fun"><br>Fun</td><td align="center"><img src="docs/screenshots/en/fun_orchard.png" width="220" alt="Orchard"><br>Orchard</td><td align="center"><img src="docs/screenshots/en/fun_fishing.png" width="220" alt="Fishing"><br>Fishing</td></tr></table>

### Friends: meet and mail

When a friend has a board too, the two can become friends. Swipe left on the main screen and tap **FRIENDS**: **MEET** is at
the top and your friends are listed below. Both boards need this firmware or newer.

**Meet (boards side by side)**: both open **MEET** and each board finds the other when they are close.
Tap the other board and say yes on both; the two screens show the same 4-digit code, and once it matches you
are friends. While the page is open the boards talk directly over radio (ESP-NOW) and home Wi-Fi pauses; it
comes back when the page closes or after 3 idle minutes.

**Names**: friends see you under the name on the white label at the top of the **FRIENDS** page. Tap it to choose
your own, up to 11 letters. Friends get it at your next meeting or sync, once their board also has a version with
this feature. Two friends with the same name? Open one and tap the name at the top to give a nickname; only your
board shows it. To go back to the original name, clear the box and tap **OK**.

With a friend nearby:

- **Play**: the two Pokémon run, catch and dance together; when both kids tap their own Pokémon at once, they high-five.
- **Gift**: pick something from the bag; it only goes if the friend accepts, otherwise it comes back.
- **Trade**: each kid picks one Pokémon from their farm, both see the pair, and once both say yes they swap. Only farm Pokémon (never the companion), two different species, and never a species the other board already has: on its farm, as its companion, in its egg or away on a stay (it says "<friend> has that one"). Pokémon out on a treasure hunt are greyed out. A lost message or a friend walking away never loses a Pokémon: at worst both keep a copy.
- **Race and gyms together**: a tournament race with a third random rival; at a gym the one who invites brings two and the friend's companion is the third. Win together and both boards get a team gift (an egg, up to 3 a day; when neither had won there before, a rare egg, or a legendary one at the league, plus a golden fruit), and each board also takes the badge if that gym is open on it. Tied results share a place on the podium, so both boards show the same order.
- **Photo**: one per friend per day, the first time you meet, kept on the SD card and shown on the friend page. The Pokédex also marks species a friend has raised (they don't count as raised by you).

**Mail (when apart)**: after meeting once, both boards know each other's mailbox. In the **FRIENDS** list a
friend you can write to says "Visit, card, gift"; one that says "Meet once to mail" (for example a friend made
before mail existed) needs one more **MEET** first. Tap the friend and pick:

- **VISIT**: your companion goes to their screen. Their board says whose Pokémon came to see them, and your
  companion stays there 3 minutes. You need a companion (not an egg), and you can visit each friend up to 3 times a day.
- **POSTCARD**: pick a messenger (your companion or any Pokémon on your farm; it only carries the card and
  doesn't leave your farm), then one of 12 phrases and one of 8 pictures. The phrases: Hello! · Miss you! ·
  Let's play! · See you tomorrow! · Good morning! · Sweet dreams! · Thank you! · You can do it! · Happy
  birthday! · Had a great day! · Won at chess today! · My Pokemon evolved!
- **GIFT**: pick a messenger, then an item from the bag. It leaves your bag when you send it.
- **Invite over**: invite the friend's Pokémon to stay with you for a whole day, a sleepover or a work day (see below).
- **VOICE**: hold the button and talk, up to 10 seconds. It plays back when you let go: tap **Send**, or **Again** to redo it. A messenger brings it like a postcard. This row only appears when your friend's board has version 2026.12.25 or newer and their own mailbox (see below): the free ntfy.sh is too small for voices. Both boards need a microSD card.

The board asks before anything goes, then says "Sent! Arrives at the next sync". Both boards need Wi-Fi. Mail
goes out and comes in at the next sync: every 15 minutes on USB, with the weather on battery, or sooner with
**SYNC NOW** at the bottom of the friends page. The friend's row shows how many postcards and gifts are
still on the way; with too many waiting, the board asks you to wait a bit.

On the friend's board the messenger walks onto the main screen and waits with an envelope or a gift box until
someone taps it ("Tap to open"). It shows the postcard or the gift, stays 3 minutes and leaves; a gift goes
into the bag. Postcards and gifts are resent every 4 hours until the friend's board confirms them; a visit is
sent only once. A gift that isn't confirmed within 14 days comes back to your bag ("A gift came back to your
bag"). You can have up to 4 friends. Meeting and mail **give no points**.

**Invite over (a longer stay)**: tap **Invite over** on the friend's page and pick one of three stays. Each one
can only be sent at certain hours (outside them it says "From 7:00"), and its button shows when the guest would
go home. Times round up to the next full hour.

| Stay | Invite between | The friend answers by | Goes home |
| --- | --- | --- | --- |
| A whole day | 7:00 and 20:00 | 12 hours later | 24 hours after saying yes |
| A sleepover | 12:00 and 21:30 | 22:00 | 9:00 the next morning |
| A work day | 6:00 and 14:00 | 15:00 | 17:00, or 2 hours after saying yes if that is later |

The invite travels like a postcard. On the friend's board a messenger brings it ("<friend> invites your
Pokemon!"); they tap **Pick one** and choose who goes (their companion or any farm Pokémon), or **Next time**.
Pokémon out on a treasure hunt can't go. If the companion goes, the board asks for a new one (**Pick a new
companion**), so the farm needs another Pokémon to take its place. While it is away it stays on its own farm
(tapping it says "<Pokémon> is at <friend>'s") and can't be traded. When the stay ends it comes home to the
farm, walks onto the main screen and says "I'm back!" and what it did.

At your place the guest arrives at the next sync ("<friend>'s <Pokémon> came to stay!") and wanders around the
main screen with your companion. Tap it to play together: a ball game on a whole day (tap the ball to kick it),
building a wall on a work day (tap the pile of bricks), and at a sleepover, from 19:00, two little beds by a
lamp (tap the lamp); earlier in the day they play ball, and whenever your companion is asleep they go to bed
too. Playing with a guest cheers your companion up once a day but gives no points. When the time is up it says
"Bye!" and goes home, and on its own board it tells how it went: the goals scored, the bricks laid or the
little beds.

One invite at a time: none while one is waiting for an answer or a guest is staying, and 24 hours between
invites. If the friend says **Next time** or doesn't answer in time, you can invite again straight away. To
invite you need a companion (not an egg, not on a treasure hunt). Nothing changes hands: the guest is only
visiting and always goes home to its own farm. Both boards need this firmware (2026.12.04 or newer).

Mail goes through an internet mailbox, [ntfy.sh](https://ntfy.sh) by default (free, no account). Everything is
encrypted and signed with the key made when the two boards paired, so the mailbox only sees noise. To use your
own mailbox, deploy the free Cloudflare Worker in [`tools/mailbox-worker`](tools/mailbox-worker/README.md) and
set `MAILBOX_URL` and `MAILBOX_KEY` in `config_private.h`. Friends belong to the save, not the board: move a
save to another board and your friends still know it.

<table><tr><td align="center"><img src="docs/screenshots/en/friends.png" width="220" alt="Friends"><br>Friends</td><td align="center"><img src="docs/screenshots/en/friends_meet.png" width="220" alt="Meet"><br>Meet</td><td align="center"><img src="docs/screenshots/en/friends_menu.png" width="220" alt="A friend nearby"><br>A friend nearby</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_play.png" width="220" alt="Play together"><br>Play together</td><td align="center"><img src="docs/screenshots/en/friends_mail.png" width="220" alt="A messenger arrives"><br>A messenger arrives</td><td align="center"><img src="docs/screenshots/en/friends_card.png" width="220" alt="Postcard"><br>Postcard</td></tr></table>

### Mega Evolution

Use a **Mega Stone** from the bag: the 41 species that have Mega sprites in PMD
SpriteCollab (Charizard X, Mewtwo Y, Gengar, Lucario, Rayquaza...) Mega Evolve
for 24 hours, then change back. They stay Mega on the farm and when you pick
them from there for your gym team. If your companion has no Mega form, the stone
is greyed out in the bag and can't be tapped. The sprites are `mons/mNNN.bin` on the SD (`tools/pack_pmd.py mega`).
Some Megas from the games, like Blastoise or Charizard Y, aren't in yet because
there are no sprites for them; the guide on the website lists the ones that are.

### Steps from an iPhone

The board can take the day's steps from the iPhone's Health app (handy when the
board stays at home). It has to be on the home Wi-Fi, plugged in or awake on battery
(screen on: press PWR first; once the screen turns itself off it goes offline to save the
battery); the phone on the same network. The code is on the stats page (settings → stats → "Phone
steps code").

In the **Shortcuts** app: Automation → New Automation → **Time of Day** (for
example 9:00 PM, daily) → Run Immediately, with these actions:

1. **Find Health Samples** where Type is **Steps** and Start Date is **Today**.
2. **Calculate Statistics**: **Sum** of the Health Samples.
3. **Get Contents of URL**: `http://tamapoke.local/steps?n=` + the Sum + `&k=` + your code.

The first time iOS asks to allow local network access: allow it. Health data is
locked while the phone is locked, so pick a time when it's usually in use (or
run the shortcut by hand). The board keeps the higher of the phone's count and
its own, so nothing is counted twice.

### Hockey practice from an iPhone

A second shortcut sends minutes of hockey practice (on a SuperDeker or anything
else): **1 point every 5 minutes, up to 6 a day**. Several sessions in a day add up,
the main screen shows today's minutes and points, and the points book has a
"hockey" line. Keep it on a parent's phone so the points stay honest.

In the **Shortcuts** app, a new shortcut with:

1. **Ask for Input**: type **Number**, prompt "Minutes of hockey practice?".
2. **Get Contents of URL**: `http://tamapoke.local/hockey?min=` + Provided Input + `&k=` + your code (the same one as for steps).
3. **Show Result** (optional): the board answers `{"ok":true,"min":15}`.

Same conditions as the steps: board plugged in or awake, phone on the home Wi-Fi.

### Rewards from a parent's iPhone

A third shortcut lets a parent give points for anything they like (chores, reading,
a good day): **0 to 100 points at a time, with no daily limit**. The board wakes up and
shows "REWARD" with the points, and the points book has a "reward" line. Keep it on
a parent's phone.

In the **Shortcuts** app, a new shortcut with:

1. **Ask for Input**: type **Number**, prompt "How many points? (1-10)".
2. **Get Contents of URL**: `http://tamapoke.local/reward?pts=` + Provided Input + `&k=` + your code (the same one as for steps).
3. **Show Result** (optional): the board answers `{"ok":true,"pts":5}`.

Same conditions as the steps: board plugged in or awake, phone on the same Wi-Fi as the board.

### Play timer for parents

A parent can choose how long to play and how long the board rests afterwards. Swipe down to
settings and tap the **padlock**:

1. The first time, choose a 4-digit parent code and type it twice. It can't be the phone steps code, because children can see that one on the stats page.
2. Choose **Play** (up to 4 hours, or **Rest now**) and **Rest** (from 5 minutes to 12 hours), then tap **START**.

The board tells you when 5 minutes and 1 minute are left. Then it locks: the screen shows your
companion asleep and how long until you can play again, and only the padlock at the bottom works,
to end the rest early with the code. Your companion is looked after in the meantime. If a trade,
a gym round with a friend or something else is halfway, the rest waits up to 3 minutes for it to finish.

Restarting the board or changing its clock does not shorten the rest. After 5 wrong codes in a row
you have to wait a minute.

It also works from a phone, once the code has been chosen on the board (same conditions as the steps):

- `http://tamapoke.local/timer?play=30&rest=60&k=` + the parent code: 30 minutes to play, then 60 to rest. `play=0` starts the rest at once.
- `http://tamapoke.local/timer?off=1&k=` + the parent code: stops it.

Forgot the code? Plug the board into a computer, open a serial console at 115200 baud and send
`TIMER CLEAR`. It removes the timer and the code; your game stays.

<table><tr><td align="center"><img src="docs/screenshots/en/play_timer.png" width="220" alt="Play timer"><br>Play timer</td><td align="center"><img src="docs/screenshots/en/rest_time.png" width="220" alt="Rest time"><br>Rest time</td></tr></table>

### World and power

- Weather from Open-Meteo: every hour when plugged in, every 3 hours on battery
  (not between 00:00 and 06:00). Rain, snow, fog and storms show on screen and
  affect moods by type; sunrise and sunset drive day and night.
- Seasons, holidays (New Year, Lunar New Year, Lantern Festival, Valentine's,
  Easter, Mother's and Father's Day, Dragon Boat, Canada Day, Mid-Autumn,
  Thanksgiving, Halloween, Christmas) and a birthday (set over serial with
  `BDAY month day`).
- **Standby clock:** plugged in and untouched for 90 seconds, the screen shows
  a large clock with the date and weather.
- Time comes from NTP at boot and every hour.

<table><tr><td align="center"><img src="docs/screenshots/en/scene_snow_night.png" width="220" alt="Snowy night"><br>Snowy night</td><td align="center"><img src="docs/screenshots/en/scene_christmas.png" width="220" alt="Christmas"><br>Christmas</td><td align="center"><img src="docs/screenshots/en/scene_halloween.png" width="220" alt="Halloween"><br>Halloween</td></tr></table>

### Stack-chan / xiaozhi (optional)

The board doesn't talk to the robot or to the language model directly: a
Stack-chan (or any other xiaozhi device) runs on the xiaozhi voice service,
and xiaozhi gives each agent an MCP endpoint that outside tools can join. Copy
it from the MCP page of the assistant's app (it looks like
`wss://api.xiaozhi.me/mcp/?token=...`) into **Stack-chan voice control** on the
Wi-Fi page. Which model the agent uses (Qwen, DeepSeek...) makes no difference.

With that endpoint saved and USB power, the board stays online as an
MCP server. A xiaozhi agent (for example on a Stack-chan) can then check the
pet's status and feed it, play with it, bathe it, put it to bed or wake it,
give candy or medicine, report chess points and Pokédex progress, buy cheap
items and list the farm.

## Development

```bash
./test/run_tests.sh            # host tests (C++)
python3 test/test_tools.py     # sketch and tool checks
python3 tools/test_i18n_formats.py
```

- Chinese, Japanese and Korean font: `tools/make_zh_font.py` builds `zhfont.h`
  from the WenQuanYi BDF files in the U8g2 repository (`tools/font/bdf`), with
  only the characters that are actually drawn. Run it again after adding Chinese,
  Japanese or Korean text.
- Russian font: `tools/make_cyr_font.py` builds `cyrfont.h` from the 5x8
  Cyrillic font of the U8g2 Arduino library (`src/clib/u8g2_fonts.c`), with a
  square period instead of its cross-shaped one.
- Region pictures: `tools/make_regions.py` builds `regions.h` and the `bgN.bin`
  backgrounds from `tools/assets/regions_source.png`.
- Pokédex data: generated from PokéAPI (`tools/gen_dex*.py`).
- Serial console at 115200 baud for debugging, for example `HEALTH`, `STATS`,
  `SHOT` (screen dump), `WX`, `SYNC`.
- Before publishing, `tools/privacy_check.py` scans what would be uploaded for
  the values in `config_private.h` and an optional local `.privacy_denylist`.
  It can run as a `pre-push` hook.
- Website: `website/` is a Next.js static site (`npm ci && npm run build`, output
  in `website/out`). The Website workflow publishes it to GitHub Pages together
  with the installer (`web/`). Its tournament uses a port of `sport.h`: after
  changing `sport.h`, run `bash website/scripts/check-sport.sh` to compare the two.
- CI doesn't run for changes that only touch `website/`, `web/`, `docs/` or
  Markdown files.

## Credits

- Original project: [socquique/TamaPoke](https://github.com/socquique/TamaPoke)
  by Quique Tortosa and contributors.
- Sprites: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
  (CC BY-NC 4.0; per-sprite credits in its `tracker.json`).
- Species data and names: [PokéAPI](https://pokeapi.co).
- Chinese, Japanese and Korean font: WenQuanYi Bitmap Song, from the
  [U8g2](https://github.com/olikraus/u8g2) repository.
- Russian font: X11 misc-fixed 5x8 (public domain), from U8g2.
- Badge names in other languages: WikiDex, Poképédia, PokéWiki, Pokémon Central
  Wiki, the Korean Pokémon Wiki (Fandom) and Bulbapedia.
- Weather data by [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0).
- Chess data from the [chess.com Published-Data API](https://www.chess.com/news/view/published-data-api).
- Libraries: Arduino_GFX (moononournation), SensorLib and XPowersLib (Lewis
  He), U8g2 (olikraus), ArduinoJson (Benoît Blanchon), WebSockets (Markus
  Sattler).
- Region landscapes: AI-generated for this project.

## License

- Code: CC BY-NC-ND 4.0 from 21 December 2026, see [LICENSE](LICENSE).
  Personal use only: you may build it, play with it and give unchanged copies
  away for free, but not sell it, sell boards or kits that run it, charge to
  install it, or share changed versions. Copies published earlier keep their
  license (MIT up to 28 November 2026, CC BY-NC-SA 4.0 up to version
  2026.12.20), and the lines still from the MIT-licensed upstream v1.18 stay
  MIT.
- Sprites (`tools/sdcard/mons`): CC BY-NC 4.0, from PMD SpriteCollab. Don't
  use them commercially.
- Upstream's 3D case on MakerWorld: CC BY-NC-SA. The 3D model on the website
  (`website/public/models/tamapoke_case.glb`) is made from it, under the same
  license; see [website/case3d](website/case3d/README.md).
- Pokémon names and characters belong to their owners.
