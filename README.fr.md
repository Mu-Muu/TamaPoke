<div align="center">

<img src="docs/banner.png" alt="TamaPoke sur l'écran rond : horloge de veille, fiche du Pokémon, le jardin (écran principal), couverture de région du Pokédex et magasin" width="100%">

# TamaPoke with Chess

Un doux compagnon Pokémon qui vit grâce à de vraies parties sur **chess.com**.<br>
Jouez aux échecs, gagnez des points et dépensez-les en bonbons, œufs et potions pour un compagnon qui grandit au fil des jours<br>
dans un petit jardin en pixels, avec des amis de sa ferme, des œufs qui éclosent à leur rythme et un nouveau lieu à visiter chaque matin.

[![chess.com](https://img.shields.io/badge/chess.com-games%20%E2%86%92%20points-81B64C?logo=chessdotcom&logoColor=white)](#pourquoi-ce-projet)
[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://mu-muu.github.io/TamaPoke/web/?lang=fr)
[![Pokémon](https://img.shields.io/badge/Pok%C3%A9mon-1025-FFCB05)](#en-chiffres)
[![Images d'animation](https://img.shields.io/badge/animation%20frames-97%2C162-8E6BD8)](#en-chiffres)
[![Board](https://img.shields.io/badge/board-ESP32--S3%20AMOLED%201.75-E7352C?logo=espressif&logoColor=white)](#matériel)
[![UI](https://img.shields.io/badge/UI-11%20languages-4C9BE8)](README.zh-CN.md)

**[Points chess.com](#pourquoi-ce-projet)** · **[En chiffres](#en-chiffres)** · **[Différences](#différences-avec-loriginal)** · **[Matériel](#matériel)** · **[Boîtier](#boîtier-imprimé-en-3d)** · **[Compiler et flasher](#compiler-et-flasher)** · **[Comment jouer](#comment-jouer)**

[English](README.md) · [简体中文](README.zh-CN.md) · [Español](README.es.md) · **Français** · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Português](README.pt.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Nederlands](README.nl.md)

<a href="https://mu-muu.github.io/TamaPoke/?lang=fr#build"><img src="docs/demo.gif" alt="La vraie carte dans son boîtier sur un bureau : un soir de Noël enneigé dans le jardin, et le Pokémon reçoit une friandise" width="360"></a>

</div>

**[Site web](https://mu-muu.github.io/TamaPoke/?lang=fr)** : faites éclore un œuf, essayez un problème d'échecs et lancez une course dans votre navigateur, et regardez une [vidéo de la vraie carte](https://mu-muu.github.io/TamaPoke/?lang=fr#build). Vous découvrez le jeu ? Lisez le **[guide du joueur](https://mu-muu.github.io/TamaPoke/guide/?lang=fr)**.

**[Installez-le depuis votre navigateur](https://mu-muu.github.io/TamaPoke/web/?lang=fr)** (Chrome ou Edge sur un ordinateur, sans Arduino).

Un animal virtuel Pokémon pour la **Waveshare ESP32-S3-Touch-AMOLED-1.75** (écran
AMOLED rond 466×466 tactile). Il est parti de
[socquique/TamaPoke](https://github.com/socquique/TamaPoke) v1.18 et a été
développé séparément depuis, comme une simulation de vie plus lente et plus douce : les **1025** espèces, une interface en **onze
langues**, aucun combat, et un compagnon qui grandit au fil des jours dans son propre
jardin, où des amis de sa ferme viennent jouer, des œufs éclosent et des voyages commencent.

> [!IMPORTANT]
> **Usage personnel uniquement.** Vous pouvez le fabriquer et y jouer vous-même. Le
> vendre, vendre des cartes ou des kits qui le font tourner, faire payer son installation et partager
> des versions modifiées est interdit. Le code est sous CC BY-NC-ND 4.0 ; les sprites viennent
> de PMD SpriteCollab (CC BY-NC 4.0). Pokémon est © Nintendo / Creatures /
> GAME FREAK / The Pokémon Company ; ce projet n'est ni affilié à eux ni
> approuvé par eux. Voir [Crédits](#crédits) et [Licence](#licence).

## En chiffres

| | |
|---|---|
| **1 025** | Pokémon dans le Pokédex, venus de neuf régions. 983 d'entre eux sont animés et peuvent être élevés. |
| **97 162** | images d'animation réparties en 16 098 animations : marcher, dormir, manger, sautiller… Toutes dessinées par les artistes de [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab). |
| **973 + 41** | formes chromatiques et formes Méga |
| **201** | lieux où voyager, sur des cartes originales en pixel art. Le crépuscule, la nuit, la pluie et l'hiver leur donnent 1 275 apparences différentes. |
| **72** | arènes, plus un Conseil 4 et un Maître dans chacune des neuf régions |
| **11** | épreuves sportives, 13 fêtes et 15 médailles |
| **11** | langues, avec 696 textes à l'écran dans chacune |
| **1 325** | tests automatisés qui vérifient les règles du jeu |

Compté par script à partir des fichiers de la version 2026.12.31. Les 42 autres Pokémon n'ont pas
encore de sprites animés : ils n'ont qu'un numéro et un nom dans le Pokédex.

## Pourquoi ce projet

J'ai fait ce projet pour ma fille. Elle adore les échecs, mais comme tout enfant, elle perd
parfois l'envie de s'entraîner. Alors ce petit compagnon vit des échecs : les parties qu'elle joue sur
chess.com deviennent des points, et les points achètent bonbons, potions, œufs et
accessoires pour son compagnon.

**Jouer sur chess.com → la carte se synchronise chaque nuit → les points achètent bonbons, œufs et
potions → le lendemain matin, le Pokémon se réjouit des parties de la veille.**

- Seules les vraies parties comptent : parties avec 10 minutes ou plus de temps de base, ou parties quotidiennes.
  Le blitz, le bullet et les parties contre des bots ne comptent pas. Une victoire rapporte 10 points, une nulle 7
  et une défaite 5 (une partie perdue apprend autant qu'une partie gagnée), et les nouveaux records
  personnels (classement, tactiques, Puzzle Rush) donnent des bonus : l'entraînement paie.
- Tout le reste ne rapporte que quelques points (pas, petite récolte de la
  ferme), donc les échecs restent la principale façon d'en gagner.
- Les soins de base (manger, jouer, bain, dormir) sont toujours gratuits. Ne pas jouer aux échecs ne fait
  jamais de mal au Pokémon ; jouer rend juste sa vie plus riche.
- La carte se synchronise une fois par nuit, et le lendemain le Pokémon se réjouit des parties
  de la veille (« Tu as gagné 3 fois! »).
- Elle lit seulement les données publiques de chess.com pour un seul pseudo (via
  [l'API Published-Data](https://www.chess.com/news/view/published-data-api)) :
  aucune connexion, aucun mot de passe, et rien n'est jamais publié sur chess.com.
- Le pseudo se saisit sur la page de configuration Wi-Fi de la carte (voir [Wi-Fi](#wi-fi)),
  donc la version de l'installateur web gagne aussi des points d'échecs. Si vous compilez le firmware
  vous-même, vous pouvez aussi définir une valeur par défaut dans `config_private.h` (voir
  [Réglages personnels](#réglages-personnels)).

## Différences avec l'original

| | Original v1.18 | TamaPoke with Chess |
|---|---|---|
| Espèces | Gén 1 (151) | Gén 1 à 9 (1025), une page de Pokédex par région |
| Langues | 8 | 11 : anglais, chinois simplifié, espagnol, français, allemand, italien, portugais, japonais, coréen, avec les noms officiels des Pokémon, des champions d'arène et des badges dans chacune, plus le russe et le néerlandais (avec les noms anglais) |
| Croissance | +1 niveau par heure, évolution par niveau, stats de combat, mini-jeu de balle | évolution selon l'âge avec des niveaux qui suivent, une journée de Méga-Évolution, natures, maladies, aptitudes, aucun combat |
| Tournoi | — | onze épreuves contre deux Pokémon au hasard (piste, piscine, sauts, haltères, escalade, plongeon, patinage, flambeau, cross), jouées selon les stats et le type, sans combat |
| Arènes | — | 8 arènes par région (72), épreuves d'équipe à 3 contre 3 face aux champions d'arène et à leurs Pokémon de l'anime, badges, Conseil 4 et Maître |
| Jeux | — | verger, pêche, mine et chasse au trésor selon le type ; coûtent des points d'échecs, donnent des fruits qui renforcent l'entraînement, des œufs et des éclats de Méga-Gemme |
| Amis | — | posez deux cartes côte à côte pour devenir amis : jouer ensemble, cadeaux, échanges de Pokémon de la ferme, photos, courses et arènes ensemble ; à distance, visites, cartes postales, cadeaux, messages vocaux (avec une boîte aux lettres personnelle) et invitations pour toute la journée, une soirée pyjama ou une journée au chantier (tout est chiffré) |
| Autonome | — | planificateur de comportement, bulles de dialogue, prend soin de lui quand il est branché |
| Collection | galerie Pokédex, série, lien, médailles | ajoute ferme, album, page de stats, accessoires |
| Points | — | parties chess.com, pas (aussi depuis un iPhone), entraînement de hockey, bonus de région → magasin et jeux |
| Écran principal | fonds selon le biome et le moment de la journée | un jardin en pixels vu de dessus (l'ancienne vue rapprochée reste dans les réglages) |
| Vie au jardin | — | trois amis de la ferme à la maison avec 29 scènes ensemble, œufs à minuterie, voyages vers 201 lieux originaux, un atlas avec tampons et cartes postales |
| Monde | — | vraie météo, lever et coucher du soleil, saisons, fêtes, paysages de chaque région |
| Parents | — | un minuteur de jeu : on joue un moment, puis la carte se verrouille pour un temps de repos ; seul le code parent y met fin plus tôt |
| Extras | batterie, atténuation de l'écran, installateur web | ajoute horloge de veille, heure NTP, copie sur SD (quotidienne ou à la demande), contrôle de Stack-chan en option |

## Matériel

- [ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  (Standard ou -G ; l'original précise que la version « -B » est livrée dans un boîtier
  qui ne convient pas, et que la « 1.75C » est une autre carte).
- Une carte microSD (FAT32) pour les sprites, les cartes de voyage, la ferme, l'album et les copies.
- En option : une batterie LiPo 3.7 V avec prise MX1.25 (vérifiez la polarité), et un petit
  haut-parleur sur le connecteur haut-parleur MX1.25.
- En option : le boîtier Poké Ball imprimé en 3D de l'original
  ([MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)),
  avec 3 vis M2×4 mm et 4 aimants disques (6×2 mm). Voir
  [Boîtier imprimé en 3D](#boîtier-imprimé-en-3d).

### Boîtier imprimé en 3D

Le boîtier est la Poké Ball du projet d'origine sur
[MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi),
un remix de [« Pokeball » par yoyothechicken](https://makerworld.com/es/models/839922-pokeball).
La carte se loge dans la moitié rouge du haut, l'écran incliné vers vous ; la
batterie et le haut-parleur optionnels vont dans la moitié blanche du bas. Les fichiers et
réglages d'impression sont sur la page MakerWorld. Ses étapes pour le firmware concernent le
projet d'origine : pour celui-ci, utilisez l'[installateur web](#installateur-web).

En plus des pièces imprimées (deux moitiés, un anneau de charnière, le cache du bouton d'alimentation,
le bouton et les 4 goupilles d'alignement), il vous faut :

- 3 vis M2×4 mm et un petit tournevis cruciforme
- 4 aimants disques, 6×2 mm
- un peu de colle pour le bouton
- en option : une batterie LiPo d'environ 42 × 25,5 × 11 mm et un haut-parleur d'environ
  30,5 × 20,5 × 6,7 mm (les tailles indiquées sur la page MakerWorld) ; un câble USB-C
  droit la recharge par la fente sur le côté, sans ouvrir la boule

Le montage :

1. **Flashez la carte et préparez la carte SD d'abord**, tant que la carte est facile d'accès
   (voir [Compiler et flasher](#compiler-et-flasher)).
2. **Carte :** posez-la dans la moitié du haut, l'écran tourné vers l'extérieur par la
   fenêtre, et fixez-la avec les 3 vis M2×4 mm. Serrez juste assez pour que la carte
   ne bouge plus. Placez-la doucement : ne pliez ni ne tirez jamais la nappe de l'écran,
   sinon l'écran peut lâcher.
3. **Bouton d'alimentation** (seulement sur la version « bouton d'alimentation externe ») : placez
   le cache imprimé sur le bouton PWR de la carte.
4. **Batterie et haut-parleur** (en option) : mettez-les dans leurs logements de la moitié
   du bas et branchez-les sur les connecteurs BAT et SPK de la carte.
5. **Goupilles d'alignement :** enfoncez les 4 goupilles dans les trous du bord, les deux de 8 mm
   à l'arrière et les deux de 6 mm à l'avant.
6. **Aimants :** enfoncez les 4 aimants dans leurs logements. Vérifiez que les deux
   moitiés s'attirent avant de coller quoi que ce soit.
7. **Charnière :** clipsez chaque moitié sur l'anneau de charnière. L'anneau imprimé d'un seul tenant est
   le plus simple ; s'il ne tourne pas librement, imprimez l'autre anneau et passez un petit
   bout de filament de 1,75 mm dedans comme axe. La boule s'ouvre alors
   comme un coquillage et les aimants la gardent fermée.
8. **Bouton :** emboîtez le bouton intérieur dans le bouton extérieur et collez-le sur l'une
   des moitiés.

## Compiler et flasher

Le plus simple est l'[installateur web](#installateur-web) : un navigateur suffit.
Pour compiler le firmware vous-même, voir [Compiler avec Arduino](#compiler-avec-arduino).

### Installateur web

1. Sur un ordinateur, ouvrez l'[installateur web](https://mu-muu.github.io/TamaPoke/web/?lang=fr)
   dans **Chrome** ou **Edge** (les autres navigateurs ne savent pas parler aux appareils USB).
2. Branchez la carte avec un câble USB-C, appuyez sur **Installer TamaPoke** et choisissez le
   port de la carte. Cela prend environ une minute.
3. **Erase device :** cochez-le seulement pour une carte neuve ou qui avait un autre
   firmware. **Pour une mise à jour, laissez-le décoché :** l'installateur n'écrit alors
   que le programme, et votre Pokémon, vos points, vos amis et le Wi-Fi restent. Le cocher
   efface la carte, Pokémon compris.
4. Aucun port n'apparaît ? Essayez un autre câble (certains ne font que charger), ou maintenez **BOOT**
   en branchant la carte.
5. **Carte SD :** appuyez sur **Télécharger les fichiers SD** sur la même page (ou prenez
   `tamapoke-sd.zip` dans la
   [dernière version](https://github.com/Mu-Muu/TamaPoke/releases/latest)),
   décompressez-le, copiez le dossier `mons` à la racine d'une carte microSD en FAT32, mettez
   la carte dans la carte ESP32 et redémarrez-la. Voir [Carte SD](#carte-sd).
6. **Wi-Fi :** glissez vers le bas jusqu'aux **RÉGLAGES** et touchez **Wi-Fi** (voir [Wi-Fi](#wi-fi)).

La version de l'installateur a des réglages neutres : une interface en anglais (changez la langue dans
les réglages), l'heure et la météo de l'endroit de votre connexion internet (trouvé
dès que la carte est en ligne) ou d'une ville saisie sur la page Wi-Fi, et les
points chess.com dès que vous saisissez un pseudo sur cette même page.

### Compiler avec Arduino

Cœur Arduino **esp32 3.3.x** (testé avec 3.3.10) et ces bibliothèques
(versions testées) :

| Bibliothèque | Version | Utilisation |
|---|---|---|
| GFX Library for Arduino | 1.6.9 | écran CO5300 en QSPI, framebuffer en PSRAM |
| SensorLib | 0.5.1 | tactile CST9217, horloge RTC PCF85063, centrale inertielle QMI8658 |
| XPowersLib | 0.3.3 | gestion d'alimentation AXP2101 et bouton PWR |
| U8g2 | 2.36.19 | polices |
| ArduinoJson | 7.4.3 | chess.com, Open-Meteo, MCP |
| WebSockets (Markus Sattler) | 2.7.2 | Stack-chan / xiaozhi MCP |

Réglages de la carte : **ESP32S3 Dev Module**, Flash **16MB**, PSRAM **OPI**,
partition **16M Flash (3MB APP/9.9MB FATFS)**, USB CDC On Boot **Enabled**.

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" --output-dir build .
arduino-cli upload --fqbn "$FQBN" -p /dev/cu.usbmodemXXXX --input-dir build .
```

Les 76 premières cartes de voyage sont un fichier de plus, [`web/firmware/places.bin`](web/firmware/places.bin), écrit une seule fois dans
la partition `ffat` (une mise à jour du firmware le laisse en place ; l'installateur web l'écrit aussi). Les cartes des
201 lieux se trouvent toutes sur la [carte SD](#carte-sd). Pour écrire le fichier :

```bash
esptool --chip esp32s3 --port /dev/cu.usbmodemXXXX write-flash 0x610000 places.bin
```

### Réglages personnels

Le nom du propriétaire, le pseudo chess.com, les coordonnées météo et le fuseau horaire vont dans
`config_private.h`, ignoré par git (une ville ou un pseudo saisi sur la
page Wi-Fi est prioritaire). Copiez
[`config_private.example.h`](config_private.example.h) en `config_private.h`
et remplissez-le. Sans lui, le firmware se compile avec les valeurs d'exemple neutres de
[`config.h`](config.h) (lieu trouvé grâce à la connexion, pseudo chess.com
seulement depuis la page Wi-Fi).

| Réglage | Rôle |
|---|---|
| `OWNER_NAME` | nom utilisé dans quelques phrases (« Je t'aime, … ! », anniversaire) ; 16 octets max |
| `CHESS_USER` | pseudo chess.com par défaut ; celui saisi sur la page Wi-Fi est prioritaire ; vide = seulement depuis la page Wi-Fi |
| `WX_LAT`, `WX_LON`, `WX_TZ` | lieu pour la météo et fuseau horaire IANA (`/` écrit `%2F`) ; sans eux (et sans ville sur la page Wi-Fi), la carte trouve son lieu grâce à la connexion internet |
| `LOCAL_TZ` | chaîne de fuseau horaire POSIX pour NTP |
| `TZ_STD_OFFSET_H`, `TZ_DST_NA` | décalage UTC standard en heures, et si la règle d'heure d'été États-Unis/Canada s'applique (inutilisé quand le lieu vient de la page Wi-Fi ou de la connexion : l'horloge prend alors le décalage actuel de ce lieu via Open-Meteo, heure d'été comprise) |
| `MAILBOX_URL`, `MAILBOX_KEY` | boîte aux lettres pour le courrier entre amis ; ntfy.sh par défaut, rien à régler. Pour votre propre Cloudflare Worker, son adresse et sa clé (voir « Amis » plus bas) |

### Carte SD

Téléchargez `tamapoke-sd.zip` depuis la
[dernière version](https://github.com/Mu-Muu/TamaPoke/releases/latest), décompressez-le et copiez son dossier `mons`
à la racine de la carte SD, pour que les fichiers se retrouvent dans `/mons/` (environ 320 Mo : sprites, sprites shiny,
miniatures du Pokédex, les 9 paysages de région et les cartes de voyage). Le dossier
[`tools/sdcard/mons`](tools/sdcard/mons) de ce dépôt contient les mêmes images, mais pas les
7 fichiers des cartes de voyage. `python3 tools/send_sd.py` peut aussi envoyer des fichiers par USB, mais c'est lent pour l'ensemble complet.

**Vous jouez déjà ? Ajoutez les nouvelles cartes de voyage** sans recommencer à zéro. Mettez d'abord le programme à jour
(étape 3 ci-dessus, sans cocher « Erase device »). Choisissez ensuite une méthode :

- **Avec le câble :** laissez la carte SD dans le TamaPoke, ouvrez
  l'[installateur web](https://mu-muu.github.io/TamaPoke/web/?lang=fr) et appuyez sur **Envoyer les nouvelles cartes**. Cela prend environ une minute et
  l'écran reste figé pendant ce temps. Pas besoin de redémarrer. En cas d'interruption, appuyez de nouveau sur le bouton :
  il n'envoie alors que ce qui manque.
- **Avec un lecteur de carte :** téléchargez `tamapoke-maps.zip` depuis la
  [dernière version](https://github.com/Mu-Muu/TamaPoke/releases/latest) et décompressez-le. Éteignez le TamaPoke,
  retirez la carte SD et copiez les 7 fichiers **dans** le dossier `mons` de la carte SD. Ne remplacez surtout pas le
  dossier : il contient les images des Pokémon. Remettez la carte SD et rallumez le TamaPoke.

**La carte SD doit être en FAT32.** Si la carte ESP32 ne peut pas la lire, elle continue sans la
carte SD et n'y touche pas : formatez la carte SD en FAT32 sur un ordinateur (attention : cela efface tout ce que contient la carte SD),
recopiez les fichiers et redémarrez.

**Si l'écran affiche Vérifie la carte SD pendant que vous jouez,** le TamaPoke n'a pas pu lire les cartes de voyage. Enfoncez bien la carte SD
dans son emplacement : le TamaPoke réessaie tout seul et continue. S'il affiche **Mets la SD et redémarre**, insérez
votre carte SD et redémarrez le TamaPoke.

### Wi-Fi

Sur la page des réglages, touchez **Wi-Fi**. La carte ouvre un point d'accès nommé
`TamaPoke` ; connectez-y un téléphone et ouvrez `192.168.4.1` (la page est dans la
langue de la carte). Saisissez jusqu'à trois réseaux (par exemple maison, école et un
partage de connexion : la carte rejoint le plus fort qu'elle capte ; 2.4 GHz seulement, donc
sur un partage iPhone activez Optimiser la compatibilité ; un Wi-Fi public avec page de connexion,
comme dans les aéroports et les hôtels, ne marche pas car la carte ne peut pas la valider : utilisez alors un partage
de connexion), et si vous le souhaitez
votre ville et votre pseudo chess.com. La ville règle le fuseau horaire de l'horloge
(avec l'heure d'été) et la météo ; si plusieurs lieux portent ce nom, ajoutez
l'État ou le pays après une virgule (`Springfield, IL`, `Lyon, France`). La
carte la cherche sur [Open-Meteo](https://open-meteo.com/en/docs/geocoding-api)
la prochaine fois qu'elle est en ligne, affiche « Ville réglée » (ou « Ville introuvable »), et la
page indique ensuite le lieu trouvé. Sans ville, une carte qui n'a pas de lieu
propre dans `config_private.h` (comme la version de l'installateur web) le trouve grâce à
sa connexion internet avec [ipapi.co](https://ipapi.co/) une fois en ligne
(ce service voit l'adresse IP publique de la carte, comme tout site avec lequel elle
communique). L'horloge suit le fuseau horaire du téléphone qui a enregistré cette page (la
page le lit dans les réglages du téléphone), car la sortie du fournisseur d'accès
peut être loin, même dans un autre fuseau ; dans ce cas, la météo vient de
la ville qui donne son nom au fuseau du téléphone (`America/Chicago` → Chicago). Avec
un VPN ou certains partages de connexion, le lieu peut être faux ; une ville saisie
ici est alors prioritaire. La case **Régions faciles** rend le jeu plus rapide : une région
ouvre la suivante dès que 10 de ses Pokémon, n'importe lesquels, sont enregistrés, au lieu de tous
les communs et les rares (les régions déjà ouvertes le restent si on la décoche). Le dernier champ, **Commande vocale Stack-chan**, sert uniquement
pour un Stack-chan ou un autre assistant vocal xiaozhi (voir
[Stack-chan / xiaozhi](#stack-chan--xiaozhi-facultatif)) ; sinon, laissez-le
vide. Tout est stocké uniquement sur la carte et n'est jamais réaffiché (la page
indique seulement quels réseaux sont enregistrés, et la ville trouvée). Laissez un champ vide pour garder ce qui était
enregistré, ou saisissez `-` pour effacer un réseau (dans son nom), la ville (retour
à la valeur par défaut, ou au lieu trouvé via la connexion), le pseudo ou l'adresse de la commande vocale. Après un nouveau pseudo, la prochaine synchro
note seulement l'état actuel de ce compte.

## Comment jouer

### Écrans

L'écran principal est le **jardin**, vu de dessus : votre compagnon s'y promène partout, devant et derrière
les objets, avec les amis de sa ferme, les oeufs que vous avez posés et un panneau pour [voyager](#voyager). Il
suit la lumière, la météo, les saisons et les fêtes. Si vous voulez vous occuper d'un seul
Pokémon, les réglages le passent en **VUE** : l'ancien gros plan de votre compagnon seul devant le
paysage de sa région. Tant qu'il y a des œufs dans le jardin ou que votre compagnon est en voyage, vous voyez quand même le jardin ou la carte de voyage,
et le TamaPoke vous indique quand le mode VUE revient. (L'éclosion, l'évolution et les adieux utilisent toujours ce gros plan.)

Depuis l'écran principal :

| Geste | Ouvre |
|---|---|
| glisser à **droite** | Pokédex : une couverture par région, glissez encore pour la région suivante, touchez une couverture pour ouvrir sa grille (haut/bas pour les pages, touchez un Pokémon pour ses détails) |
| glisser à **gauche** | activités : la ferme (bouton album en bas), le tournoi, les arènes, les jeux, les amis et l'atlas |
| glisser vers le **haut** | la fiche du Pokémon : profil, aptitudes, médailles (glissez à gauche/droite pour les pages) |
| glisser vers le **bas** | réglages : horloge (24 heures, ou 12 heures avec AM/PM), unité de température (°C/°F), écran principal (**JARDIN**, ou **VUE** pour le gros plan de votre compagnon seul), pourcentage de batterie toujours affiché dans le jardin (désactivé au départ), son (fort, moyen, doux ou coupé), Wi-Fi, langue, copie (en faire une maintenant ou la restaurer), stats, luminosité de l'écran (trois niveaux), synchro des échecs immédiate, et un cadenas pour le [minuteur de jeu](#minuteur-de-jeu-pour-les-parents) des parents |
| toucher les **points** en haut | magasin (objets, oeufs, accessoires) |
| **appui long** sur le Pokémon | l'envoyer à la ferme, ou le relâcher |

Boutons en bas : **Nourrir** (baie, bonbon, médicament), **Jouer**,
**Lumière** (dormir / réveil) et **Bain** (nettoie les cacas). L'anneau autour de chaque
bouton montre son besoin. Pendant que votre compagnon dort, Nourrir, Jouer et Bain deviennent gris.

Touchez votre compagnon pour voir son nom, son humeur et la **batterie**. Dans le jardin, la ligne du haut
n'affiche que l'heure et vos points ; la batterie apparaît toute seule pendant la charge ou sous 20 %.
Pour voir le pourcentage en permanence, activez le bouton de la batterie (**%**) sous l'horloge dans les réglages.
(Le mode VUE affiche toujours la batterie.)

Toucher le Pokémon : tapez pour le caresser, frottez d'avant en arrière, tapez deux fois pour le faire
sauter, touchez sa tête ou son ventre, chatouillez-le (trop, et il s'agace), faites-le glisser
pour qu'il marche, dessinez un cercle pour le faire tourner. Incliner la carte le fait descendre la pente,
la poser face cachée l'endort, et une forte secousse lui donne le tournis.

<table><tr><td align="center"><img src="docs/screenshots/en/tap_pet.png" width="220" alt="Touchez votre compagnon : nom, humeur et batterie"><br>Touchez votre compagnon : nom, humeur et batterie</td><td align="center"><img src="docs/screenshots/en/sleep.png" width="220" alt="Écran principal (endormi la nuit)"><br>Écran principal (endormi la nuit)</td><td align="center"><img src="docs/screenshots/en/card.png" width="220" alt="Fiche du Pokémon"><br>Fiche du Pokémon</td><td align="center"><img src="docs/screenshots/en/settings.png" width="220" alt="Réglages"><br>Réglages</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/scene_view.png" width="220" alt="Le mode VUE (réglages)"><br>Le mode VUE (réglages)</td><td align="center"><img src="docs/screenshots/en/stats.png" width="220" alt="Statistiques"><br>Statistiques</td><td align="center"><img src="docs/screenshots/en/standby.png" width="220" alt="Horloge de veille"><br>Horloge de veille</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/activities.png" width="220" alt="Activités (glisser à gauche)"><br>Activités (glisser à gauche)</td></tr></table>

### Soins

- Quatre besoins de 0 à 100 : nourriture, joie, énergie et hygiène. Ils baissent chaque
  minute quand il est éveillé, et bien plus lentement quand il dort. Les cacas font baisser l'hygiène.
- Un besoin à 10 ou moins compte comme une **négligence** (une par heure au plus).
  Deux cacas ou plus, un surpoids ou un besoin à 20 ou moins peuvent le rendre
  **malade** : donnez-lui un médicament, sinon toutes les 2 heures de maladie comptent comme une négligence. S'il
  reste malade et éveillé pendant 10 minutes, il prend tout seul un médicament dans le
  sac. Il ne dépense jamais vos points : sans médicament dans le sac, il reste
  malade jusqu'à ce que vous lui en donniez un.
- Si les quatre besoins restent à 0 pendant une heure, un bouton de fuite apparaît.
- **Nuit :** si la lumière est encore allumée, il s'endort tout seul à 23:00 et
  se réveille à 07:00. Éteindre l'écran avec PWR l'endort aussi, et
  seul un nouvel appui sur PWR le rallume : les touchers sont alors ignorés, pour qu'il
  ne se réveille pas dans une poche (si vous l'avez posé face cachée, le retourner
  marche aussi).
- **Sur batterie :** après 5 minutes sans que personne ne le touche, l'écran s'éteint
  tout seul et il s'endort, exactement comme si vous aviez appuyé sur PWR ; ses
  besoins baissent donc à peine pendant votre absence. Appuyez sur PWR pour le réveiller. Branché, l'écran
  reste allumé et affiche plutôt l'horloge de veille.
- **Soins autonomes :** branché et sans être touché pendant 10 minutes,
  il remonte à 50 tout besoin sous 40, un par minute, et il ne
  tombe pas malade. Il le fait en silence : pas d'animation, pas de son, et l'horloge de veille
  reste affichée. Cela ne compte pas comme vos soins.
- **Natures** (tirées à l'éclosion ; une menthe du magasin en tire une nouvelle) : tranquille,
  gourmand, joueur, propre, dormeur. Un besoin baisse un peu plus vite et son soin
  préféré rapporte plus.

<table><tr><td align="center"><img src="docs/screenshots/en/care_feed.png" width="220" alt="Repas"><br>Repas</td><td align="center"><img src="docs/screenshots/en/care_bath.png" width="220" alt="Bain"><br>Bain</td><td align="center"><img src="docs/screenshots/en/care_pat.png" width="220" alt="Caresse sur la tête"><br>Caresse sur la tête</td></tr></table>

### Grandir

- L'évolution dépend de l'**âge**, pareil pour toutes les lignées : la première à 3 jours, la
  seconde à 5 jours. Chaque négligence la retarde de 2 heures et tous les besoins doivent
  être à 40 ou plus. Quand il est prêt, un bouton permet d'évoluer ou de garder la
  forme actuelle.
- Le **niveau** suit l'évolution : à chaque stade, il monte jusqu'au niveau où cette
  espèce évolue dans les jeux (Bulbizarre 16, Herbizarre 32) juste au moment
  où elle doit évoluer. En forme finale, ou en attendant d'évoluer, il gagne un niveau
  toutes les 4 heures, jusqu'à 100. Médailles de niveau à 10, 20 et 30.
- En forme finale, après **7 jours**, il demande à se reposer (vous pouvez choisir de rester
  ensemble encore un peu). Il part alors à la **ferme**, où vous pouvez le reprendre
  à tout moment ; l'album garde sa page, et vous faites éclore un nouvel oeuf.
- **Aptitudes** (0-100, pas de combats) : la force (potion force) ralentit la perte d'énergie
  jusqu'à 50%, la vitesse (potion vitesse) ralentit la perte de joie jusqu'à 50%, et
  l'endurance augmente de 1 toutes les 3 heures de bons soins (l'écran éteint compte en
  journée ; le sommeil de nuit et la lumière éteinte la mettent en pause) et réduit le risque de
  tomber malade jusqu'à 60%. La potion d'endurance n'est pas vendue : on la trouve dans
  l'herbe de l'écran principal et lors des chasses au trésor de Jeux, et elle attend sur la page
  récolte du sac. Au tournoi et dans les arènes, chacune aide là où
  ses stats comptent : la force avec l'Attaque, la vitesse avec la Vitesse, l'endurance avec les PV et
  la Défense.

<table><tr><td align="center"><img src="docs/screenshots/en/abilities.png" width="220" alt="Aptitudes"><br>Aptitudes</td><td align="center"><img src="docs/screenshots/en/medals.png" width="220" alt="Médailles"><br>Médailles</td></tr></table>

### Points et magasin

Vous commencez avec 10 points. Les soins de base sont gratuits.

- **chess.com** (une fois un pseudo saisi sur la page Wi-Fi ou dans
  `CHESS_USER`) : synchronisé une fois par jour à minuit, au
  prochain démarrage, ou avec **SYNCHRO**. Une partie avec 10+ minutes de temps de base ou une
  partie quotidienne rapporte 10 points pour une victoire, 7 pour une nulle et 5 pour une défaite ; les parties
  sans pendule (bots) ne comptent pas. Un nouveau record en classement rapide ou quotidien rapporte 20, chaque nouvelle centaine en rapide
  50, un nouveau record en tactiques ou Puzzle Rush 10. La première synchro, et la première après
  un changement de pseudo, enregistre seulement vos marques actuelles.
- **Pas** comptés par l'accéléromètre, même écran éteint (pas quand le
  TamaPoke est éteint par un appui long) : 1 point pour 1000 pas (5 par jour
  maximum), et 10 de plus le jour où vous atteignez 10 000. Un iPhone peut envoyer son propre compte
  (voir [Pas depuis un iPhone](#pas-depuis-un-iphone)) ; le plus élevé des deux compte.
- Compléter le Pokédex d'une région : 200 points, une couronne et un oeuf légendaire shiny
  de cette région.
- Une petite récolte quotidienne à la ferme après 07:00.
- **Récompenses de la maison** : l'iPhone d'un parent peut donner des points pour tout (tâches,
  lecture, une bonne journée), autant que le parent veut (voir [Récompenses depuis l'iPhone d'un parent](#bonus-depuis-liphone-dun-parent)).

| Objet | Points |
|---|---|
| Bonbon (joie et nourriture, mais fait grossir) | 2 |
| Médicament | 3 |
| Potion force / potion vitesse | 5 chacune |
| Potion oeuf (un oeuf du jardin attend un jour de moins ; une par jour et par oeuf) | 20 |
| Méga-Gemme (aussi avec l'or au tournoi, une par jour) | 150 |
| Menthe (donne à votre compagnon une nouvelle nature au hasard) | 50 |
| Charme chroma | 50 |
| Bonbon chroma (rend votre compagnon shiny tout de suite) | 500 |
| Oeuf commun / rare / légendaire (1 / 3 / 7 jours pour éclore) | 10 / 50 / 300 |
| Accessoires (noeud, fleur, casquette, chapeau de sorcière, haut-forme, couronne) | 15-80 |

Touchez un oeuf dans le sac pour le poser dans le jardin, jusqu'à trois à la fois. Les lunes
à côté indiquent les jours restants ; les jours changent à 07:00. Un oeuf prêt sautille et ne se
gâte jamais : touchez-le pour le faire éclore. Le bébé devient votre partenaire, et l'ancien joue avec
lui un moment puis part à la ferme. (Sans partenaire et sans personne à la ferme, un oeuf
s'ouvre tout de suite en trois touches.) La première fois que vous allumez le TamaPoke chaque jour, vous
trouvez un oeuf commun.

<table><tr><td align="center"><img src="docs/screenshots/en/yard_eggs.png" width="220" alt="Oeufs dans le jardin"><br>Oeufs dans le jardin</td><td align="center"><img src="docs/screenshots/en/hatch.png" width="220" alt="Éclosion"><br>Éclosion</td><td align="center"><img src="docs/screenshots/en/hatch_play.png" width="220" alt="Le bébé rencontre l'ancien partenaire"><br>Le bébé rencontre l'ancien partenaire</td></tr></table>

Glissez vers la gauche dans le magasin pour le sac, puis la **récolte** (ce que vous obtenez dans [Jeux](#jeux)), puis les accessoires, puis le carnet de points.

L'achat demande d'abord confirmation (OUI / NON), comme tout ce qui coûte des points dans [Jeux](#jeux).

Le **carnet de points** est la dernière page du magasin (ou touchez les points en haut du magasin) : cette semaine
jour par jour, les points gagnés (vert) et dépensés (orange), leur origine (échecs, pas, hockey, récompenses de la maison, autre) et
leur destination (magasin, jeux), et la semaine passée. Chaque lundi, l'écran principal affiche un court résumé de
la semaine passée.

<table><tr><td align="center"><img src="docs/screenshots/en/shop.png" width="220" alt="Magasin"><br>Magasin</td><td align="center"><img src="docs/screenshots/en/bag.png" width="220" alt="Sac"><br>Sac</td><td align="center"><img src="docs/screenshots/en/accessories.png" width="220" alt="Accessoires"><br>Accessoires</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/shop_confirm.png" width="220" alt="Confirmer avant d'acheter"><br>Confirmer avant d'acheter</td><td align="center"><img src="docs/screenshots/en/points_book.png" width="220" alt="Carnet de points"><br>Carnet de points</td></tr></table>

### Surprises dans l'herbe

De temps en temps, une touffe d'herbe bouge au sol de l'écran principal : touchez-la pour
découvrir ce qui s'y cache. Une par jour (deux bonbons, un médicament, une potion ou un
oeuf commun), une par semaine dès le lundi (un oeuf rare, un charme chroma ou deux potions : endurance plus force ou vitesse,
avec des étincelles bleues) et une par mois (un oeuf légendaire, une Méga-Gemme ou
cinq potions oeuf, avec des étincelles dorées). La plus précieuse apparaît en premier. Elles
ne donnent jamais de points.

<table><tr><td align="center"><img src="docs/screenshots/en/grass.png" width="220" alt="Une touffe d'herbe qui bouge"><br>Une touffe d'herbe qui bouge</td></tr></table>

### Voyager

Touchez le **panneau** en bas à droite du jardin pour
partir. Chaque jour à 07:00, votre compagnon arrive dans un autre des 201 lieux : villes, plages,
forêts, grottes, déserts et sommets enneigés, chacun avec son propre monument. Vous ne
visitez que les lieux des régions que vous avez ouvertes.

- Une carte vous dit où vous êtes arrivé. Touchez le **monument** pour obtenir le tampon du lieu.
- **Atlas :** la sixième ligne dans Activités (glisser à gauche) a une page pour chaque région de voyage. Un point
  rouge indique un lieu avec son tampon, un anneau blanc un lieu que vous avez visité et un point gris un lieu encore à
  découvrir. Un petit drapeau montre où se trouve votre compagnon aujourd'hui, et un nuage couvre les régions qui ne sont pas
  encore ouvertes. Touchez la carte pour voir les cartes postales des lieux que vous avez visités. Les tampons sont juste pour
  la collection : ils ne donnent pas de points.
- Chaque lieu a sa propre météo, et la lumière, les saisons et les fêtes y changent aussi.
  (Il ne pleut jamais dans une grotte.)
- Vos oeufs, les visiteurs quotidiens de la ferme, les repas, le jeu et le courrier voyagent avec vous.
- Un oeuf se souvient de l'endroit où vous l'avez posé : les Pokémon adaptés à ce lieu, et dans une moindre
  mesure à sa météo et à l'heure, ont plus de chances d'éclore.
- Pour rentrer, touchez le bouton **maison**. Cela prend un jour : le TamaPoke demande d'abord, et vous
  êtes à la maison le lendemain matin à 07:00. D'ici là, vous pouvez changer d'avis.

Les cartes sont du pixel art original et se trouvent sur la [carte SD](#carte-sd). Les 76 premières sont aussi
enregistrées dans le TamaPoke lui-même : même si la carte SD ne contient pas les cartes de voyage, vous pouvez visiter ces lieux-là.
La dernière ligne de la page des réglages vous indique si la carte SD les contient toutes : **Cartes de voyage 6/6**. Si un fichier manque ou est trop ancien, cette ligne donne son nom :
ajoutez de nouveau les cartes de voyage comme expliqué dans la section [Carte SD](#carte-sd).

<table><tr><td align="center"><img src="docs/screenshots/en/travel_arrive.png" width="220" alt="Arrivée dans un nouveau lieu"><br>Arrivée dans un nouveau lieu</td><td align="center"><img src="docs/screenshots/en/travel_map.png" width="220" alt="Une carte de voyage et son monument"><br>Une carte de voyage et son monument</td></tr><tr><td align="center"><img src="docs/screenshots/en/map_book.png" width="220" alt="Atlas"><br>Atlas</td><td align="center"><img src="docs/screenshots/en/postcard.png" width="220" alt="Une carte postale avec son tampon"><br>Une carte postale avec son tampon</td></tr></table>

### Pokédex, ferme et album

- Les 9 régions s'ouvrent dans l'ordre : la suivante s'ouvre dès que toutes les espèces
  communes et rares de la précédente ont été enregistrées. Les œufs ne donnent que des espèces
  des régions ouvertes. Si **Régions faciles** est coché sur la page Wi-Fi, 10 espèces
  enregistrées d'une région suffisent pour ouvrir la suivante ; si l'option est désactivée plus tard,
  les régions déjà ouvertes le restent.
- La **ferme** garde sur la carte SD les compagnons que vous y envoyez. Ils continuent de
  grandir lentement (au tiers de la vitesse jusqu'à l'âge d'évoluer,
  puis au dixième, et sans évoluer), reviennent en bonne santé, et
  traversent parfois l'écran principal. Les espèces de la ferme ne sortent ni des
  œufs ni des évolutions. La ferme garde un seul Pokémon par espèce : si l'un est déjà
  là, un autre de la même espèce ne peut pas entrer (vous pouvez le relâcher à la place).
  Touchez le cœur sur la page d'un Pokémon de la ferme pour en faire un favori : les favoris
  passent en premier sur la page Ferme (les autres suivent dans l'ordre du Pokédex) et quand vous choisissez
  des Pokémon pour les arènes et les JEUX.
- **Amis à la maison :** dans le jardin, trois Pokémon de la ferme
  se relaient pour tenir compagnie à votre compagnon. Ils sont choisis chaque jour à 07:00.
  Ensemble, ils jouent, partagent des baies et font pousser des légumes, une étape par jour. De temps
  en temps, ils se chamaillent, mais se réconcilient toujours en moins d'une minute, plus vite si vous touchez
  le nuage de pluie ou caressez les deux. Une fois qu'ils se connaissent un peu, caresser le même trois fois de suite
  peut rendre l'autre jaloux : caressez-le aussi. Plus ils passent de temps ensemble, plus ils deviennent
  amis : touchez le visiteur pour voir ses cœurs. Les bons amis se tiennent plus près, mangent
  ensemble et dorment côte à côte. Les amitiés sont gardées sur la carte SD.
- L'**album** garde une page par compagnon parti, avec les dates, le niveau,
  les médailles et la façon dont son histoire s'est terminée.
- Une **copie** du jeu est écrite sur la SD une fois par jour (les infos Wi-Fi ne
  sont pas incluses). Dans les réglages, ouvrez **COPIE** et touchez **SAUVER** pour faire
  une nouvelle copie. **RESTAURER** ramène le jeu à cette copie, compagnon compris.
  Les deux boutons demandent confirmation. Si votre compagnon actuel n'est pas celui de la copie
  (autre espèce, ou autre Pokémon de la même espèce) et que la ferme n'a aucun Pokémon
  de son espèce, il part d'abord à la ferme pour que vous le gardiez.
- **Passer à un autre appareil :** touchez **SAUVER** sur l'ancien appareil. Flashez le nouvel
  appareil, puis insérez la carte SD de l'ancien (elle contient aussi la ferme, l'album
  et les photos d'amis). Quand la carte contient une copie, l'écran de départ affiche
  **RESTAURER** avec sa date. Touchez-le et confirmez sans choisir de starter.
  Réglez ensuite le Wi-Fi pour que l'heure soit juste. Quand le nouvel appareil fonctionne bien,
  effacez l'ancien avec l'installateur web, pour que deux appareils ne partagent pas le même jeu.

<table><tr><td align="center"><img src="docs/screenshots/en/dex_cover.png" width="220" alt="Couverture de région"><br>Couverture de région</td><td align="center"><img src="docs/screenshots/en/dex_locked.png" width="220" alt="Région bloquée"><br>Région bloquée</td><td align="center"><img src="docs/screenshots/en/dex_grid.png" width="220" alt="Grille de région"><br>Grille de région</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/dex_detail.png" width="220" alt="Fiche Pokédex"><br>Fiche Pokédex</td><td align="center"><img src="docs/screenshots/en/farm.png" width="220" alt="Ferme"><br>Ferme</td><td align="center"><img src="docs/screenshots/en/album.png" width="220" alt="Album"><br>Album</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_garden.png" width="220" alt="Amis à la maison : jardinage"><br>Amis à la maison : jardinage</td></tr></table>

### Tournoi

Depuis l'écran principal, glissez vers la gauche et touchez **TOURNOI**, puis choisissez l'une des onze épreuves. Votre
compagnon affronte deux Pokémon tirés au hasard, chaque épreuve sur son propre
site. Personne ne touche l'écran et personne ne se bat : tout se déroule tout seul.

Les résultats dépendent de ce qu'est chaque Pokémon : les stats de son espèce (chaque épreuve
les pèse à sa façon), ses gènes et son entraînement, son stade d'évolution, la Méga-Évolution
(+15%) et son type. Les rivaux reçoivent des gènes et un entraînement au hasard, et chaque
épreuve a sa part de chance, donc le plus fort ne gagne pas toujours.

| Épreuve | Ce qui compte | Bonus de type | Lieu |
|---|---|---|---|
| 100m sprint | vitesse | Électrik +15%, Combat +10% (Roche, Acier -10%) | piste d'athlétisme avec tribunes |
| Haies | vitesse et saut | Combat +15%, Insecte +10% (Roche, Acier -10%) | piste avec haies |
| 50m nage | vitesse et endurance | Eau +25%, Glace +10% (Feu, Roche -15%) | piscine avec lignes d'eau |
| Saut long | force et vitesse | Combat, Vol +15% (Roche, Acier -10%) | élan, planche et bac à sable |
| Saut haut | force | Vol +25%, Psy +15% (Roche, Acier -15%) | barre et tapis |
| Haltères | force et stabilité | Combat +20%, Acier, Roche +15% (Vol, Fée, Insecte -10%) | scène avec projecteurs |
| Escalade | force et vitesse | Roche +20%, Sol +15%, Insecte +10% (Eau, Acier -10%) | mur d'escalade |
| Plongeon | technique | Eau +20%, Psy, Vol, Fée +10% (Feu, Roche -15%) | plongeoir et piscine |
| Patinage | vitesse | Glace +25%, Fée +10% (Feu -15%) | patinoire |
| Flambeau | endurance | Feu +25%, Dragon +10% (Eau, Glace -10%) | route en ville |
| Cross | un peu de tout | Ténèbres, Spectre +15%, Poison, Plante +10% (Acier, Roche -10%) | sentier en forêt avec troncs |

Une médaille d'or lui remonte le moral et, la première de chaque jour, rapporte une **Méga-Gemme**.
Concourir le fatigue un peu ; il ne peut pas participer s'il dort, s'il est malade ou très fatigué.

<table><tr><td align="center"><img src="docs/screenshots/en/tournament_menu.png" width="220" alt="Tournoi"><br>Tournoi</td><td align="center"><img src="docs/screenshots/en/tournament_race.png" width="220" alt="Flambeau"><br>Flambeau</td><td align="center"><img src="docs/screenshots/en/tournament_podium.png" width="220" alt="Podium"><br>Podium</td></tr></table>

### Arènes

Depuis l'écran principal, glissez vers la gauche et touchez **ARENES**. Chaque région a 8 arènes (72 en
tout) avec les champions et les badges des jeux, et trois Pokémon que chaque champion
utilisait dans l'anime. Ça reste du sport, pas des combats : chaque arène choisit les trois
épreuves qui conviennent le mieux à son type, et c'est un duel d'équipes à 3 contre 3.

- Votre équipe, c'est votre compagnon plus deux Pokémon choisis dans la ferme (il faut
  qu'il y en ait au moins deux). Avant de commencer, vous pouvez changer qui fait quelle épreuve ; le
  champion place chacun des siens là où il est le meilleur.
- Chaque épreuve est un face-à-face : gagnez-en deux sur trois et le badge est à vous.
- Les arènes s'ouvrent avec leur région et se suivent dans l'ordre : il faut le badge de
  la précédente. Un essai par arène et par jour.
- Chaque arène est plus dure que la précédente : les Pokémon des champions ont de meilleurs gènes et
  plus d'entraînement. Quelques équipes bien trop fortes dans leurs propres épreuves (celle de Tarak,
  par exemple) ont été adoucies, pour qu'une ferme bien élevée puisse gagner toutes les ligues.
- Les badges 2, 4 et 6 d'une région donnent aussi un œuf rare, le badge 8 un œuf légendaire.
- Avec les 8 badges, la **Ligue** de la région s'ouvre : le Conseil 4 puis le
  Maître, l'un après l'autre (un essai par jour). La première victoire donne un
  œuf légendaire et un Charme Chroma.

La liste des arènes sert aussi de boîte à badges : glissez à gauche/droite pour changer de région.

<table><tr><td align="center"><img src="docs/screenshots/en/gyms_list.png" width="220" alt="Arènes et badges"><br>Arènes et badges</td><td align="center"><img src="docs/screenshots/en/gyms_detail.png" width="220" alt="Une arène"><br>Une arène</td><td align="center"><img src="docs/screenshots/en/gyms_lineup.png" width="220" alt="Équipe"><br>Équipe</td></tr></table>

### Jeux

Depuis l'écran principal, glissez vers la gauche et touchez **Jeux**. Il y a quatre activités et
chaque type en a une. Votre compagnon y va s'il est du bon type (réveillé, en bonne santé
et pas trop fatigué) ; sinon, vous en choisissez un du bon type à la ferme : collectionner
des types différents est donc payant.

| Activité | Types | Coût | Comment | Ce que vous obtenez |
|---|---|---|---|---|
| Verger | Plante, Insecte, Sol, Poison, Fée | 8 par parcelle | 3 parcelles en temps réel : planter, arroser une fois (mûr en 12 h, 24 h sans arrosage), récolter | 2-3 fruits |
| Pêche | Eau, Glace, Dragon | 5 | lancer, puis toucher quand le flotteur plonge | poissons, perles, de temps en temps un oeuf de type Eau |
| Mine | Roche, Acier, Combat, Feu | 10 | taper sur le rocher jusqu'à ce qu'il casse | éclats de Méga-Gemme (10 font une gemme), parfois un oeuf fossile |
| Trésor | Normal, Vol, Électrik, Psy, Spectre, Ténèbres | 8 | il part pour une heure, puis vous le récupérez | bonbons, médicaments, potions, un accessoire, rarement un charme chroma |

Les jeux **coûtent des points et n'en rapportent jamais** : les points viennent toujours des échecs. Les échecs
portent aussi chance le jour même : si vous avez joué, une trouvaille de plus dans chaque
activité ; si vous avez gagné, les trouvailles rares sont deux fois plus probables.

- Les **fruits** augmentent l'entraînement : fruit force, fruit endurance et fruit vitesse
  +3 chacun, le fruit d'or +3 aux trois et la joie au maximum. Jusqu'à 3 par jour et par
  Pokémon font progresser (ensuite, ce n'est qu'un goûter). L'entraînement aide au
  tournoi et dans les arènes, et les Pokémon de la ferme peuvent aussi manger des fruits (touchez-en un en
  haut de leur page dans la ferme), car les coéquipiers d'arène utilisent leur propre entraînement.
- Le **poisson** le rassasie, une **perle** le rend très heureux. Poissons et fruits sont aussi dans le
  menu **Nourrir** (une deuxième rangée, quand vous en avez).
- Pendant que le compagnon est parti chercher un trésor, l'écran principal affiche un panneau
  avec les minutes restantes.

<table><tr><td align="center"><img src="docs/screenshots/en/fun_list.png" width="220" alt="Jeux"><br>Jeux</td><td align="center"><img src="docs/screenshots/en/fun_orchard.png" width="220" alt="Verger"><br>Verger</td><td align="center"><img src="docs/screenshots/en/fun_fishing.png" width="220" alt="Pêche"><br>Pêche</td></tr></table>

### Amis : se voir, écrire

Quand un ami a aussi un TamaPoke, les deux peuvent devenir amis. Glissez vers la gauche sur l'écran principal et touchez **AMIS** : **SE VOIR** est en
haut et vos amis sont listés en dessous. Les deux appareils ont besoin de ce firmware ou d'un plus récent.

**Se voir (appareils côte à côte)** : ouvrez tous les deux **SE VOIR** et chaque appareil trouve l'autre quand ils sont proches.
Touchez l'autre appareil et dites oui sur les deux ; les deux écrans affichent le même code à 4 chiffres, et s'il correspond, vous
êtes amis. Tant que la page est ouverte, les appareils se parlent directement par radio (ESP-NOW) et le Wi-Fi de la maison se met en pause ; il
revient quand la page se ferme ou après 3 minutes d'inactivité.

**Noms** : vos amis vous voient sous le nom inscrit sur l'étiquette blanche en haut de la page **AMIS**.
Touchez-la pour choisir le vôtre, 11 lettres au maximum. Vos amis le recevront la prochaine fois que vous vous
verrez ou à la prochaine synchro, dès que leur appareil aura lui aussi une version avec cette fonction. Deux amis
portent le même nom ? Ouvrez la page de l'un d'eux et touchez le nom en haut pour lui donner un surnom ; seul
votre appareil l'affiche. Pour revenir au nom d'origine, videz le champ et touchez **OK**.

Avec un ami à côté :

- **Jouer** : les deux Pokémon courent, attrapent et dansent ensemble ; quand les deux enfants touchent leur propre Pokémon en même temps, ils se tapent dans la main.
- **Cadeau** : choisissez un objet dans le sac ; il ne part que si l'ami l'accepte, sinon il revient.
- **Échanger** : chaque enfant choisit un Pokémon de sa ferme, les deux voient la paire, et une fois que les deux disent oui, l'échange se fait. Uniquement des Pokémon de la ferme (jamais le partenaire), deux espèces différentes, et jamais une espèce que l'autre appareil a déjà : dans sa ferme, comme partenaire, dans son oeuf ou partie en séjour (il affiche « <ami> en a déjà un »). Les Pokémon partis chercher un trésor sont grisés. Un message perdu ou un ami qui s'éloigne ne fait jamais perdre de Pokémon : au pire, les deux gardent une copie.
- **Course et arènes ensemble** : une course du tournoi avec un troisième rival au hasard ; dans une arène, celui qui invite amène deux Pokémon et le partenaire de l'ami est le troisième. Gagnez ensemble et les deux appareils reçoivent un cadeau d'équipe (un oeuf, jusqu'à 3 par jour ; si aucun des deux n'y avait encore gagné, un oeuf rare, ou légendaire à la ligue, plus un fruit d'or), et chaque appareil prend aussi le badge si cette arène y est ouverte. Les ex aequo partagent une place sur le podium, donc les deux appareils affichent le même ordre.
- **Photo** : une par ami et par jour, la première fois que vous vous voyez, gardée sur la carte SD et affichée sur la page de l'ami. Le Pokédex marque aussi les espèces qu'un ami a élevées (elles ne comptent pas comme élevées par vous).

**Écrire (à distance)** : après s'être vus une fois, les deux appareils connaissent la boîte aux lettres de l'autre. Dans la liste **AMIS**, un
ami à qui vous pouvez écrire affiche « Visite, carte, cadeau » ; s'il affiche « Voyez-vous d'abord » (par exemple un ami ajouté
avant l'arrivée du courrier), il faut d'abord un nouveau **SE VOIR**. Touchez l'ami et choisissez :

- **VISITE** : votre partenaire va sur son écran. Son appareil indique à qui est le Pokémon venu le voir, et votre
  partenaire y reste 3 minutes. Il faut un partenaire (pas un oeuf), et vous pouvez rendre visite à chaque ami jusqu'à 3 fois par jour.
- **CARTE** : choisissez un messager (votre partenaire ou n'importe quel Pokémon de votre ferme ; il porte seulement la carte et
  ne quitte pas votre ferme), puis une des 12 phrases et une des 8 images. Les phrases : Coucou! · Pense à toi! ·
  On joue! · A demain! · Bonjour! · Beaux rêves! · Merci! · Tu vas y arriver! · Bon
  anniversaire! · Super journée! · J'ai gagné aux échecs! · Mon Pokémon a évolué!
- **CADEAU** : choisissez un messager, puis un objet du sac. Il quitte votre sac au moment de l'envoi.
- **Inviter** : invitez le Pokémon de l'ami à séjourner chez vous pour toute une journée, une soirée pyjama ou une journée au chantier (voir plus bas).
- **VOIX** : gardez le bouton appuyé et parlez, 10 secondes au maximum. Quand vous relâchez, vous entendez votre message : touchez **Envoyer**, ou **Refaire** pour recommencer. Un messager l'apporte comme une carte. Cette ligne n'apparaît que si l'appareil de votre ami a la version 2026.12.25 ou une version plus récente, et sa propre boîte aux lettres (voir plus bas) : le service gratuit ntfy.sh est trop limité pour les messages vocaux. Il faut une carte microSD dans les deux appareils.

L'appareil demande confirmation avant tout envoi, puis affiche « Envoyé! Arrive à la prochaine synchro ». Les deux appareils ont besoin du Wi-Fi. Le courrier
part et arrive à la prochaine synchro : toutes les 15 minutes sur USB, avec la météo sur batterie, ou plus tôt avec
**SYNCHRO** en bas de la page des amis. La ligne de l'ami montre combien de cartes et de cadeaux sont
encore en route ; s'il y en a trop en attente, l'appareil vous demande d'attendre un peu.

Sur l'appareil de l'ami, le messager arrive sur l'écran principal et attend avec une enveloppe ou un paquet cadeau jusqu'à ce que
quelqu'un le touche (« Touche: ouvrir »). Il montre la carte ou le cadeau, reste 3 minutes et repart ; un cadeau va
dans le sac. Les cartes et les cadeaux sont renvoyés toutes les 4 heures jusqu'à ce que l'appareil de l'ami les confirme ; une visite n'est
envoyée qu'une fois. Un cadeau non confirmé sous 14 jours revient dans votre sac (« Un cadeau est revenu dans ton
sac »). Vous pouvez avoir jusqu'à 4 amis. Se voir et écrire **ne rapporte aucun point**.

**Inviter (un séjour plus long)** : touchez **Inviter** sur la page de l'ami et choisissez un des trois séjours. Chacun
ne peut être envoyé qu'à certaines heures (en dehors, il affiche « Dès 7 h »), et son bouton indique quand l'invité
rentrerait chez lui. Les heures sont arrondies à l'heure pleine suivante.

| Séjour | Inviter entre | L'ami répond avant | Retour à la maison |
| --- | --- | --- | --- |
| Toute la journée | 7:00 et 20:00 | 12 heures plus tard | 24 heures après le oui |
| Soirée pyjama | 12:00 et 21:30 | 22:00 | 9:00 le lendemain matin |
| Au chantier | 6:00 et 14:00 | 15:00 | 17:00, ou 2 heures après le oui si c'est plus tard |

L'invitation voyage comme une carte. Sur l'appareil de l'ami, un messager l'apporte (« <ami> invite ton
Pokémon ! ») ; l'ami touche **Choisir** et désigne qui part (son partenaire ou un Pokémon de la ferme), ou **Plus tard**.
Les Pokémon partis chercher un trésor ne peuvent pas y aller. Si le partenaire part, l'appareil en demande un nouveau (**Choisis ton
partenaire**), donc la ferme doit avoir un autre Pokémon pour prendre sa place. Pendant son absence, il reste dans sa propre ferme
(le toucher affiche « <Pokémon> est chez <ami> ») et ne peut pas être échangé. À la fin du séjour, il rentre à la
ferme, arrive sur l'écran principal, dit « Me revoilà ! » et raconte ce qu'il a fait.

Chez vous, l'invité arrive à la prochaine synchro (« De chez <ami>, voici <Pokémon> ! ») et se promène sur
l'écran principal avec votre partenaire. Touchez-le pour jouer ensemble : un jeu de ballon pour toute une journée (touchez le ballon pour tirer),
la construction d'un mur au chantier (touchez le tas de briques), et pour une soirée pyjama, dès 19:00, deux petits lits près d'une
lampe (touchez la lampe) ; plus tôt dans la journée ils jouent au ballon, et dès que votre partenaire dort, ils vont se coucher
aussi. Jouer avec un invité remonte le moral de votre partenaire une fois par jour mais ne rapporte aucun point. Quand c'est l'heure, il dit
« Au revoir ! » et rentre chez lui, et sur son propre appareil il raconte comment ça s'est passé : les buts marqués, les briques posées ou les
petits lits.

Une invitation à la fois : aucune tant qu'une attend une réponse ou qu'un invité séjourne, et 24 heures entre deux
invitations. Si l'ami répond **Plus tard** ou ne répond pas à temps, vous pouvez réinviter tout de suite. Pour
inviter, il faut un partenaire (pas un oeuf, pas parti chercher un trésor). Rien ne change de main : l'invité est seulement
en visite et rentre toujours dans sa propre ferme. Les deux appareils ont besoin de ce firmware (2026.12.04 ou plus récent).

Le courrier passe par une boîte aux lettres sur Internet, [ntfy.sh](https://ntfy.sh) par défaut (gratuite, sans compte). Tout est
chiffré et signé avec la clé créée quand les deux appareils se sont associés, donc la boîte ne voit que du bruit. Pour utiliser votre
propre boîte, déployez le Cloudflare Worker gratuit de [`tools/mailbox-worker`](tools/mailbox-worker/README.md) et
définissez `MAILBOX_URL` et `MAILBOX_KEY` dans `config_private.h`. Les amis appartiennent à la sauvegarde, pas à l'appareil : déplacez une
sauvegarde sur un autre appareil et vos amis la reconnaissent toujours.

<table><tr><td align="center"><img src="docs/screenshots/en/friends.png" width="220" alt="Amis"><br>Amis</td><td align="center"><img src="docs/screenshots/en/friends_meet.png" width="220" alt="Se voir"><br>Se voir</td><td align="center"><img src="docs/screenshots/en/friends_menu.png" width="220" alt="Un ami à côté"><br>Un ami à côté</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_play.png" width="220" alt="Jouer ensemble"><br>Jouer ensemble</td><td align="center"><img src="docs/screenshots/en/friends_mail.png" width="220" alt="Un messager arrive"><br>Un messager arrive</td><td align="center"><img src="docs/screenshots/en/friends_card.png" width="220" alt="Carte"><br>Carte</td></tr></table>

### Méga-Évolution

Utilisez une **Méga-Gemme** du **SAC** : les 41 espèces qui ont des sprites Méga dans PMD
SpriteCollab (Méga-Dracaufeu X, Méga-Mewtwo Y, Ectoplasma, Lucario, Rayquaza...) méga-évoluent
pendant 24 heures, puis redeviennent normales. Elles restent Méga à la ferme et quand vous les
choisissez là-bas pour votre équipe d'arène. Si votre compagnon n'a pas de forme Méga, la gemme
est grisée dans le sac et ne peut pas être touchée. Les sprites sont `mons/mNNN.bin` sur la SD (`tools/pack_pmd.py mega`).
Certaines Méga des jeux, comme Méga-Tortank ou Méga-Dracaufeu Y, ne sont pas encore là car
il n'existe pas de sprites pour elles ; le guide du site web liste celles qui y sont.

### Pas depuis un iPhone

La carte peut récupérer les pas du jour depuis l'app Santé de l'iPhone (pratique quand la
carte reste à la maison). Elle doit être sur le Wi-Fi de la maison, branchée ou allumée sur batterie
(écran allumé : appuyez d'abord sur PWR ; dès que l'écran s'éteint tout seul, elle se déconnecte pour économiser la
batterie) ; le téléphone doit être sur le même réseau. Le code est sur la page des statistiques (réglages → statistiques → « Code pas
du mobile »).

Dans l'app **Shortcuts** : Automation → New Automation → **Time of Day** (par
exemple 9:00 PM, chaque jour) → Run Immediately, avec ces actions :

1. **Find Health Samples** où Type est **Steps** et Start Date est **Today**.
2. **Calculate Statistics** : **Sum** des Health Samples.
3. **Get Contents of URL** : `http://tamapoke.local/steps?n=` + la Sum + `&k=` + votre code.

La première fois, iOS demande l'accès au réseau local : autorisez-le. Les données Santé sont
verrouillées quand le téléphone l'est, alors choisissez une heure où il est souvent utilisé (ou
lancez le raccourci à la main). La carte garde le plus grand des deux nombres, celui du téléphone ou
le sien, donc rien n'est compté deux fois.

### Entraînement de hockey depuis un iPhone

Un deuxième raccourci envoie des minutes d'entraînement de hockey (sur un SuperDeker ou autre
chose) : **1 point toutes les 5 minutes, jusqu'à 6 par jour**. Plusieurs séances dans la journée s'additionnent,
l'écran principal affiche les minutes et les points du jour, et le carnet de points a une
ligne « hockey ». Gardez-le sur le téléphone d'un parent pour que les points restent honnêtes.

Dans l'app **Shortcuts**, un nouveau raccourci avec :

1. **Ask for Input** : type **Number**, question « Minutes d'entraînement de hockey ? ».
2. **Get Contents of URL** : `http://tamapoke.local/hockey?min=` + Provided Input + `&k=` + votre code (le même que pour les pas).
3. **Show Result** (facultatif) : la carte répond `{"ok":true,"min":15}`.

Mêmes conditions que pour les pas : carte branchée ou allumée, téléphone sur le Wi-Fi de la maison.

### Bonus depuis l'iPhone d'un parent

Un troisième raccourci permet à un parent de donner des points pour ce qu'il veut (tâches, lecture,
une bonne journée) : **de 0 à 100 points à la fois, sans limite par jour**. La carte se réveille et
affiche « BONUS » avec les points, et le carnet de points a une ligne « bonus ». Gardez-le sur
le téléphone d'un parent.

Dans l'app **Shortcuts**, un nouveau raccourci avec :

1. **Ask for Input** : type **Number**, question « Combien de points ? (1-10) ».
2. **Get Contents of URL** : `http://tamapoke.local/reward?pts=` + Provided Input + `&k=` + votre code (le même que pour les pas).
3. **Show Result** (facultatif) : la carte répond `{"ok":true,"pts":5}`.

Mêmes conditions que pour les pas : carte branchée ou allumée, téléphone sur le même Wi-Fi que la carte.

### Minuteur de jeu pour les parents

Un parent peut choisir combien de temps on joue et combien de temps la carte se repose ensuite. Glissez vers le bas pour ouvrir
les réglages et touchez le **cadenas** :

1. La première fois, choisissez un code parent à 4 chiffres et tapez-le deux fois. Ce ne peut pas être le code des pas du mobile, car les enfants peuvent le voir sur la page des statistiques.
2. Choisissez **Jouer** (jusqu'à 4 heures, ou **Repos immédiat**) et **Repos** (de 5 minutes à 12 heures), puis touchez **LANCER**.

La carte prévient quand il reste 5 minutes, puis 1 minute. Ensuite, elle se verrouille : l'écran montre votre
compagnon endormi et le temps qui reste avant de pouvoir rejouer, et seul le cadenas en bas fonctionne,
pour terminer le repos plus tôt avec le code. Pendant ce temps, on prend soin de votre compagnon. Si un échange,
une épreuve d'arène avec un ami ou autre chose est en cours, le repos attend jusqu'à 3 minutes que ce soit fini.

Redémarrer la carte ou changer son heure ne raccourcit pas le repos. Après 5 mauvais codes de suite,
il faut attendre une minute.

Cela marche aussi depuis un téléphone, une fois le code choisi sur la carte (mêmes conditions que pour les pas) :

- `http://tamapoke.local/timer?play=30&rest=60&k=` + le code parent : 30 minutes de jeu, puis 60 de repos. `play=0` lance le repos tout de suite.
- `http://tamapoke.local/timer?off=1&k=` + le code parent : l'arrête.

Code oublié ? Branchez la carte à un ordinateur, ouvrez une console série à 115200 bauds et envoyez
`TIMER CLEAR`. Cela efface le minuteur et le code ; votre partie est conservée.

<table><tr><td align="center"><img src="docs/screenshots/en/play_timer.png" width="220" alt="Temps de jeu"><br>Temps de jeu</td><td align="center"><img src="docs/screenshots/en/rest_time.png" width="220" alt="Temps de repos"><br>Temps de repos</td></tr></table>

### Monde et alimentation

- Météo d'Open-Meteo : toutes les heures sur secteur, toutes les 3 heures sur batterie
  (pas entre 00:00 et 06:00). Pluie, neige, brouillard et orages s'affichent à l'écran et
  influencent l'humeur selon le type ; le lever et le coucher du soleil règlent le jour et la nuit.
- Saisons, fêtes (Nouvel An, Nouvel An chinois, fête des lanternes, Saint-Valentin,
  Pâques, fête des mères et des pères, fête des bateaux-dragons, fête du Canada, fête de la mi-automne,
  Action de grâce, Halloween, Noël) et un anniversaire (réglé par le port série avec
  `BDAY month day`).
- **Horloge de veille :** branchée et sans être touchée pendant 90 secondes, la carte affiche
  une grande horloge avec la date et la météo.
- L'heure vient de NTP au démarrage et toutes les heures.

<table><tr><td align="center"><img src="docs/screenshots/en/scene_snow_night.png" width="220" alt="Nuit enneigée"><br>Nuit enneigée</td><td align="center"><img src="docs/screenshots/en/scene_christmas.png" width="220" alt="Noël"><br>Noël</td><td align="center"><img src="docs/screenshots/en/scene_halloween.png" width="220" alt="Halloween"><br>Halloween</td></tr></table>

### Stack-chan / xiaozhi (facultatif)

La carte ne parle pas directement au robot ni au modèle de langage : un
Stack-chan (ou tout autre appareil xiaozhi) passe par le service vocal xiaozhi,
et xiaozhi donne à chaque agent un point d'accès MCP que des outils externes peuvent rejoindre. Copiez-le
depuis la page MCP de l'app de l'assistant (il ressemble à
`wss://api.xiaozhi.me/mcp/?token=...`) dans **Contrôle vocal Stack-chan** sur la
page Wi-Fi. Le modèle utilisé par l'agent (Qwen, DeepSeek...) ne change rien.

Avec ce point d'accès enregistré et une alimentation USB, la carte reste en ligne comme
serveur MCP. Un agent xiaozhi (par exemple sur un Stack-chan) peut alors voir l'état du
Pokémon et le nourrir, jouer avec lui, le laver, le coucher ou le réveiller,
donner un bonbon ou un médicament, annoncer les points d'échecs et la progression du Pokédex, acheter des objets
bon marché et lister la ferme.

## Développement

```bash
./test/run_tests.sh            # host tests (C++)
python3 test/test_tools.py     # sketch and tool checks
python3 tools/test_i18n_formats.py
```

- Police chinoise, japonaise et coréenne : `tools/make_zh_font.py` génère `zhfont.h`
  à partir des fichiers BDF WenQuanYi du dépôt U8g2 (`tools/font/bdf`), avec
  seulement les caractères vraiment affichés. Relancez-le après avoir ajouté du texte chinois,
  japonais ou coréen.
- Police russe : `tools/make_cyr_font.py` génère `cyrfont.h` à partir de la police cyrillique 5x8
  de la bibliothèque Arduino U8g2 (`src/clib/u8g2_fonts.c`), avec un
  point carré au lieu de son point en forme de croix.
- Images des régions : `tools/make_regions.py` génère `regions.h` et les fonds `bgN.bin`
  à partir de `tools/assets/regions_source.png`.
- Données du Pokédex : générées depuis PokéAPI (`tools/gen_dex*.py`).
- Console série à 115200 bauds pour le débogage, par exemple `HEALTH`, `STATS`,
  `SHOT` (capture d'écran), `WX`, `SYNC`.
- Avant de publier, `tools/privacy_check.py` analyse ce qui serait envoyé pour y chercher
  les valeurs de `config_private.h` et d'un éventuel `.privacy_denylist` local.
  Il peut tourner comme hook `pre-push`.
- Site web : `website/` est un site statique Next.js (`npm ci && npm run build`, sortie
  dans `website/out`). Le workflow Website le publie sur GitHub Pages avec
  l'installateur (`web/`). Son tournoi utilise un portage de `sport.h` : après
  avoir modifié `sport.h`, lancez `bash website/scripts/check-sport.sh` pour comparer les deux.
- La CI ne tourne pas pour les changements qui ne touchent que `website/`, `web/`, `docs/` ou
  des fichiers Markdown.

## Crédits

- Projet d'origine : [socquique/TamaPoke](https://github.com/socquique/TamaPoke)
  par Quique Tortosa et ses contributeurs.
- Sprites : [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
  (CC BY-NC 4.0 ; crédits par sprite dans son `tracker.json`).
- Données et noms des espèces : [PokéAPI](https://pokeapi.co).
- Police chinoise, japonaise et coréenne : WenQuanYi Bitmap Song, du
  dépôt [U8g2](https://github.com/olikraus/u8g2).
- Police russe : X11 misc-fixed 5x8 (domaine public), de U8g2.
- Noms des badges dans d'autres langues : WikiDex, Poképédia, PokéWiki, Pokémon Central
  Wiki, le Wiki Pokémon coréen (Fandom) et Bulbapedia.
- Données météo par [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0).
- Données d'échecs de l'[API Published-Data de chess.com](https://www.chess.com/news/view/published-data-api).
- Bibliothèques : Arduino_GFX (moononournation), SensorLib et XPowersLib (Lewis
  He), U8g2 (olikraus), ArduinoJson (Benoît Blanchon), WebSockets (Markus
  Sattler).
- Paysages des régions : générés par IA pour ce projet.

## Licence

- Code : CC BY-NC-ND 4.0 à partir du 21 décembre 2026, voir [LICENSE](LICENSE).
  Usage personnel uniquement : vous pouvez le fabriquer, jouer avec et en donner
  gratuitement des copies inchangées, mais pas le vendre, vendre des cartes ou des kits qui le font tourner, faire payer
  son installation, ni partager des versions modifiées. Les copies publiées plus tôt gardent leur
  licence (MIT jusqu'au 28 novembre 2026, CC BY-NC-SA 4.0 jusqu'à la version
  2026.12.20), et les lignes encore issues du projet d'origine v1.18 sous licence MIT restent
  sous MIT.
- Sprites (`tools/sdcard/mons`) : CC BY-NC 4.0, issus de PMD SpriteCollab. Ne les
  utilisez pas à des fins commerciales.
- Boîtier 3D du projet d'origine sur MakerWorld : CC BY-NC-SA. Le modèle 3D du site web
  (`website/public/models/tamapoke_case.glb`) en est dérivé, sous la même
  licence ; voir [website/case3d](website/case3d/README.md).
- Les noms et personnages Pokémon appartiennent à leurs propriétaires.
