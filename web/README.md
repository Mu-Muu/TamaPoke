# TamaPoke web installer

A page that puts TamaPoke on the board from the browser (Chrome or Edge on a computer),
with no Arduino and no drivers. It uses
[ESP Web Tools](https://esphome.github.io/esp-web-tools/). Live at
<https://mu-muu.github.io/TamaPoke/web/>.

## Contents

- `index.html`: the page (English and 简体中文). Step 1 flashes the firmware;
  step 2 links to `tamapoke-sd.zip` on the latest GitHub Release, which the
  user unzips onto the microSD, and has a button that puts the new travel maps
  on the card of a board that is already in use; step 3 is the Wi-Fi setup.
- `sendmaps.js`: that button. It sends the maps over USB with the same protocol
  as `tools/send_sd.py`. Browsers without Web Serial don't show the button, only
  the link to `tamapoke-maps.zip`.
- `maps/maps.json`: the Release the maps come from (`tag`) and the name, size and
  CRC-32 of each file. The `.bin` files are not in the repository (git ignores
  them): the Website workflow takes them from `tamapoke-maps.zip` in that Release,
  checks them against this list and publishes them next to it.
- `l10n.json`: the other nine languages, one entry per `data-l="en"` block of
  `index.html`, in the same order. An empty entry (`null`) shows the English text.
- `manifest.json`: ESP Web Tools config. It flashes five parts at their own
  offsets (bootloader `0x0`, partition table `0x8000`, `boot_app0` `0xe000`,
  app `0x10000`, travel maps `0x610000` in the `ffat` partition) instead of one
  merged image, so the NVS at `0x9000` (pet, points, Wi-Fi) survives an update
  as long as "Erase device" stays unticked.
- `firmware/*.bin`: the five parts. `places.bin` is the travel map pack, built
  by `tools/make_places_pack.py` from the original pixel maps.

The public firmware is built **without** `config_private.h`, so it has the
neutral settings from `config.h`: New York time and weather, no chess.com
points.

## Regenerate

```bash
bash tools/build_web.sh
```

It compiles `HEAD` in a clean temporary worktree (no `config_private.h`, no
uncommitted changes), copies the four parts into `web/firmware/`, stamps the
version into `manifest.json`, packs the travel maps (`tools/make_trips.py`),
writes `maps/maps.json` and makes and checks two zips:

- `build/tamapoke-sd.zip` (about 15 MB): the `mons` folder with everything, for a
  new card.
- `build/tamapoke-maps.zip` (about 5 MB): only the 7 map files, with no folder
  around them, for a card that is already in use.

The maps need two things that are not in the repository: the original pixel maps, in a
`travel-plan` folder next to it, and the BDF fonts in `tools/downloads/wqy_bdf` (see
`tools/make_zh_font.py`). Without them the script stops when it gets to the maps.

The Release tag is `v<version>`, for example `v2026.12.23` (or the one you give:
`bash tools/build_web.sh v2026.12.23`). Commit `web/`, tag that commit and push the
tag, make the GitHub Release with **both** zips, and push the branch last: the page
always links to the latest release, and the Website workflow needs the maps in it. If
the branch went first, the workflow stops and the live site stays as it was; run it
again once the Release is there.

`python3 tools/web_maps.py pack v2026.12.23` does only the list and the zips, from
the files already in `build/trips/`.

## Translations

After adding, moving or changing a `data-l="en"` block, run
`python3 tools/l10n_web.py`: it puts every translation back next to its English
text. `--missing` lists what is not translated yet, and `--fill FILE fr` adds the
translations of one language.

## Test locally

Web Serial needs a secure context (`https://` or `http://localhost`):

```bash
cd web && python3 -m http.server 8000
# open http://localhost:8000 in Chrome or Edge
```

The button takes the maps from `web/maps/*.bin`, which `build_web.sh` (or
`web_maps.py pack`) leaves there. Without a board, its protocol is tested in Node
against a pretend one (no packages needed):

```bash
node --test test/test_sendmaps.mjs
```

## Deploy

The Website workflow (`.github/workflows/pages.yml`) publishes `web/` under
`/web/` when `mods` is pushed, together with the site in `website/` and the maps
from the Release.

## Updating ESP Web Tools

`index.html` loads an exact version from unpkg with Subresource Integrity.
After changing the version, recompute the hash:

```bash
curl -s https://unpkg.com/esp-web-tools@X.Y.Z/dist/web/install-button.js \
  | openssl dgst -sha384 -binary | openssl base64 -A
```

The hash only covers that entry file, not the chunks it imports.
