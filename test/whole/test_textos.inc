// Todos los textos, en los 11 idiomas, donde se pintan: textosMira() dice los que no caben, se salen o se pisan.
// Lo que cambia con el nombre se prueba con uno de cada ancho; lo demas, entero

// lo privado de Pet que hace falta para poner cada cartel y abrir todas las regiones
template <class T, typename T::type M> struct Abre { friend typename T::type miembro(T) { return M; } };
#define ABRE(tipo, campo) struct A_##campo { typedef tipo type; friend type miembro(A_##campo); }; template struct Abre<A_##campo, &Pet::campo>;
ABRE(uint32_t Pet::*, medalUntil)
ABRE(uint32_t Pet::*, milestoneUntil)
ABRE(uint32_t Pet::*, regionUntil)
ABRE(uint8_t Pet::*, regionsOpen)
typedef uint8_t Nueve[9];
ABRE(Nueve Pet::*, badges)
typedef uint8_t Dex[PET_DEX_BYTES];
ABRE(Dex Pet::*, dexReg)
#define SUYO(campo) (pet.*miembro(A_##campo()))

static void ve() { gfx->flush(); textosMira(); }
template <class F> static void ve(F pinta) {
  farmDirty = mapbookDirty = galleryDirty = shopDirty = true;  // las paginas quietas, tambien
  pinta(), textosMira();
}

// una especie por cada ancho de nombre en este idioma
static std::vector<int> deCadaAncho() {
  std::map<int, int> m;
  for (int d = 1; d <= DEX_COUNT; d++)
    if (DEX_TBL[d].rarity != R_NONE) m[textW(dexName(d), 2) * 1000 + textW(dexName(d), 3)] = d;
  std::vector<int> v;
  for (auto &e : m) v.push_back(e.second);
  return v;
}
static std::string pon(StrId f, ...) {
  char b[160];
  va_list a;
  va_start(a, f);
  vsnprintf(b, sizeof(b), T(f), a);
  va_end(a);
  return b;
}

static void txAvisos(const std::vector<int> &dex) {
  static const StrId FIJOS[] = {
    S_FR_GONE, S_NO_POINTS, S_NEED_SD, S_FR_TRADE_NO, S_ML_FULL, S_TIME_UNSET, S_NONE_LEFT, S_NONE, S_FRUIT_FULL_FARM, S_ML_SENT, S_ML_NEED_MEET, S_LINK_FAIL, S_STAMP_NEW, S_STAMP_HAD,
    S_FR_BUSY, S_FR_CANT, S_LINK_SAID_NO, S_USED, S_NO_PARTNER, S_FR_TRADE_SAME, S_FR_GIFT_BACK, S_FISH_YUM, S_CANT_USE, S_AWAY, S_NEST_POTION,
    S_FRUIT_FULL, S_MAXED, S_ASLEEP, S_FRUIT_STA_UP, S_FRUIT_RES_UP, S_FRUIT_VIT_UP, S_FRUIT_GOLD_UP, S_PEARL_HAPPY, S_PUT_ON, S_TAKE_OFF, S_MEGA_NO_FORM,
    S_MEGA_ALREADY, S_PLACE_OK, S_PLACE_BAD, S_PICK_ONE, S_PICK_TWO, S_TRIP_NO_MAPS, S_TRIP_OLD_MAPS, S_TRIP_CHECK_SD, S_TRIP_RESTART, S_BK_SAVED, S_BK_FAIL, S_NAME_SAVED, S_NAME_FAIL,
    S_WIFI_SAVED, S_WATERED, S_TRIP_BACK, S_SYNC_NONE, S_SYNC_FAIL, S_SHARD_AUTO, S_NO_SHINY_ART, S_NO_BACKUP, S_NOT_SICK, S_NEST_NONE, S_NEST_LOCKED,
    S_NEED_CHESS, S_ML_SYNCING, S_ML_NO_WIFI, S_VZ_SHORT, S_VZ_MUTE, S_VZ_NOMIC, S_ML_LIMIT, S_ML_BACK, S_MAP_NO_CARDS, S_MAP_LOCKED, S_LINK_UPDATE, S_LINK_FULL, S_LINK_FAR, S_LEAGUE_LOCKED,
    S_IS_SHINY, S_HATCH_FIRST, S_GYM_TRIED, S_FR_OLD, S_FR_GIFT_SENT, S_FARM_HAS_ONE, S_FARM_EMPTY, S_CHARM_AUTO, S_BOUGHT, S_VIEW_EGGS, S_VIEW_TRIP,
    S_NEED_GARDEN, S_NEED_FISH, S_NEED_MINE, S_NEED_QUEST, S_SICK, S_EVOLVING, S_TOO_TIRED, S_REGION_LOCKED, S_GYM_NEED_BADGE, S_NEED_FARM2, S_NEST_FULL,
    S_NEST_READY, S_NEST_TODAY, S_FAREWELL, S_G_NEED_COMP, S_NAT_EASY, S_NAT_GLUTTON, S_NAT_PLAYFUL, S_NAT_TIDY, S_NAT_LAZY, S_G_READY,
    S_PT_STARTED, S_PT_STOPPED, S_PT_CODE_OK, S_PT_WARN5, S_PT_WARN1, S_PT_DONE };
  auto di = [](const char *s) { pageBlank(); toast(s); drawToast(); ve(); };
  for (StrId s : FIJOS) di(T(s));
  const char *amigo = friendName(0);
  for (int i = 0; i < ITEM_COUNT; i++) {
    di(pon(S_FR_GIFT_GOT_FMT, T(ITEM_NAME[i])).c_str());
    di((std::string(T(S_GRASS_FOUND)) + T(ITEM_NAME[i]) + " x3").c_str());
  }
  // los de dos premios (hierba de la semana y del mes)
  for (auto &p : std::vector<std::pair<int, int>>{ { ITEM_EGG_RARE, ITEM_CANDY }, { ITEM_EGG_LEGEND, ITEM_SHINY_CHARM }, { ITEM_MEGA_STONE, ITEM_CANDY } })
    di((std::string(T(S_GRASS_FOUND)) + T(ITEM_NAME[p.first]) + " + " + T(ITEM_NAME[p.second])).c_str());
  di(pon(S_FR_TRADE_HAS_FMT, amigo).c_str());
  for (int d : dex) {
    di(guestAbroadText(d));
    di(pon(S_FR_TRADE_GOT_FMT, dexName(d)).c_str());
    di(pon(S_SHINY_NOW_FMT, dexName(d)).c_str());
  }
  for (unsigned h : { 8u, 18u }) di(pon(S_G_FROM_FMT, h).c_str());
  toastMsg = nullptr;
}

static void txFrases() {
  auto dice = [](const char *s, bool gv = true) {
    if (!s) return;
    for (int cx : { 90, 233, 380 }) {
      pageBlank();
      bubbleText = s, bubbleUntil = millis() + 1000;
      drawBubble(cx, 250);
      ve();
    }
    bubbleUntil = 0;
    if (gv) { pageBlank(); gvBubble(s, 90, 220); ve(); }  // las mismas las dice el de la granja
  };
  static const StrId SUYAS[] = { S_SAY_MORNING, S_SAY_NIGHT, S_SAY_HUNGRY, S_SAY_DIRTY, S_SAY_BORED, S_SAY_TIRED, S_SAY_CHESS_PLAYED, S_SAY_HI, S_SAY_GLUTTON,
    S_SAY_PLAYFUL, S_SAY_TIDY, S_SAY_LAZY, S_SAY_EASY, S_SAY_STROKE, S_SAY_HEAD, S_SAY_BELLY, S_SAY_TICKLE, S_SAY_ANNOYED, S_SAY_SPIN, S_SAY_YUM, S_SAY_FUN,
    S_SAY_STRETCH, S_SAY_SELFMED, S_SAY_STEP_BONUS, S_SAY_MEGA, S_SAY_MEGA_END };
  for (StrId s : SUYAS) dice(T(s), false);
  dice(pon(S_SAY_CHESS_WIN_FMT, 28u).c_str(), false);
  dice(pon(S_SAY_LOVE, OWNER_NAME).c_str(), false);
  // las de cada caracter (las propias de una especie, tambien), sin repetir
  std::set<std::string> ya;
  auto nueva = [&](const char *f) {
    char b[96];
    if (f && ya.insert(f).second) snprintf(b, sizeof(b), f, OWNER_NAME), dice(b);
  };
  for (int d = 1; d <= DEX_COUNT; d++) {
    if (gLang == LANG_ZH || gLang == LANG_EN)
      for (int k = 0; k < PS_COUNT; k++) nueva(personaSay(d, k));
    for (int k = 0; k < PK_COUNT; k++)
      if (k != PK_TONE) nueva(personaLike(d, k));
    nueva(personaOwn(d, 0)), nueva(personaOwn(d, 1));
  }
  // las visitas de un amigo
  for (StrId s : { S_GS_BYE, S_GS_WAIT, S_GS_BACK, S_GS_BEDS }) { pageBlank(); gvBubble(T(s), 380, 220); ve(); }
  for (StrId s : { S_GS_GOALS, S_GS_BRICKS }) { pageBlank(); gvBubble(pon(s, 128u).c_str(), 90, 220); ve(); }
}

static void txPrincipal(const std::vector<int> &dex) {
  const int antes = pet.speciesId;
  cardOpen = false;
  for (int d : dex) {  // el nombre arriba, los que vienen, el que se va
    pet.speciesId = d;
    char n[64];
    snprintf(n, sizeof(n), T(S_NAME_FMT), "*", dexName(d), 100u);
    const std::string llega = pon(S_VISIT_FMT, dexName(d));
    pageBlank(); drawHeader(n, UI_INK, llega.c_str()); ve();
    snprintf(n, sizeof(n), T(S_MEGA_NAME_FMT), dexName(d), " X");
    if (megaFor(d)) { pageBlank(); drawHeader(pon(S_NAME_FMT, "*", n, 100u).c_str(), UI_INK, T(S_HAPPY)); ve(); }
    pageBlank(); drawFarewellButton(); ve();
    pageBlank(); drawAwaySign(); ve();
    mailPmd.load(d, false);  // el mensajero, con su altura, y arriba la cabecera
    pageBlank(); drawRunawayButton(); ve();
    for (int l = 0; l < 4; l++) { const int de = du.level; du.level = l; pageBlank(); duosTag(dexName(d), 90, 220); ve(); du.level = de; }
    pageBlank(); gvBubble(pon(S_GS_WELCOME, friendName(0), dexName(d)).c_str(), 90, 220); ve();
    actionUntil = millis() + 5000; ve([] { render(); }); actionUntil = 0;
    confirmUntil = millis() + 5000; ve([] { render(); }); confirmUntil = 0;
    mv.on = true, mv.phase = MV_STAY, mv.m.type = MT_VISIT, mv.m.species = d, mv.m.from = linkFriendAt(0).pid, mv.t0 = millis();
    for (int x : { 90, 233, 380 }) {
      mv.x = mv.goal = x;
      mv.phase = MV_STAY; pageBlank(); drawHeader(n, UI_INK, T(S_LIKES)); drawMailVisitor(millis()); ve();
      mv.phase = MV_WAIT; pageBlank(); drawHeader(n, UI_INK, T(S_LIKES)); drawMailVisitor(millis()); ve();
    }
    mv.on = false;
  }
  pet.speciesId = antes;
  pageBlank(); drawBars(); ve();
  static const StrId ESTADO[] = { S_AWAY, S_EVOLVING, S_EATING, S_LIKES, S_SICK, S_HUNGRY, S_NEEDS_BATH, S_EXHAUSTED, S_SAD, S_CHUBBY, S_IS_SHINY, S_HAPPY, S_WX_COLD,
    S_WX_HATE_RAIN, S_WX_LIKE_SNOW, S_WX_LIKE_SUN, S_WX_LIKE_RAIN, S_FAREWELL, S_RUNAWAY, S_TO_FARM, S_GOODBYE, S_NEST_ROW, S_PICK_EGG, S_EGG_TOUCH, S_EGG_MOVES,
    S_EGG_ALMOST };
  for (StrId s : ESTADO) { pageBlank(); drawHeader(T(S_EGG_HDR), UI_INK, T(s)); ve(); }
  for (int h = S_HOL_NEWYEAR; h <= S_HOL_BIRTHDAY; h++) { pageBlank(); drawHeader(T(S_NO_PARTNER), UI_INK, pon((StrId)h, OWNER_NAME).c_str()); ve(); }
  for (int k : { 1, 2 }) { choiceKind = k; pageBlank(); drawChoiceDialog(); ve(); }
  choiceKind = 0;
  pageBlank(); drawEvolveButton(); ve();
  for (int g : { 0, 28 }) {
    lastReport.games = 28, lastReport.wins = g, lastReport.bonusPts = 100;
    pageBlank(); drawReport(); ve();
  }
  // los carteles
  auto cartel = [] { pageBlank(); drawCelebration(); ve(); };
  for (int r = 0; r < REGION_COUNT; r++) { unlockShow = r, unlockUntil = millis() + 1000; cartel(); }
  unlockUntil = 0;
  auto movil = [&](StrId t, const std::string &s) { phoneBanner = t; snprintf(hockeyMsg, sizeof(hockeyMsg), "%s", s.c_str()); hockeyUntil = millis() + 1000; cartel(); hockeyUntil = 0; };
  movil(S_HOCKEY_BANNER, pon(S_HOCKEY_MAX_FMT, 222u));
  movil(S_HOCKEY_BANNER, pon(S_HOCKEY_FMT, 222u, 100u));
  movil(S_REWARD_BANNER, pon(S_REWARD_FMT, 100u, 200u));
  for (int i = 0; i < ITEM_COUNT; i++) {
    char p1[16];
    snprintf(p1, sizeof(p1), T(S_HARVEST_PTS_FMT), 30);
    snprintf(harvestMsg, sizeof(harvestMsg), "%s  %s", p1, T(ITEM_NAME[i]));
    harvestUntil = millis() + 1000; cartel();
  }
  harvestUntil = 0;
  const uint32_t t0 = millis() ? millis() : 1;
  for (int r = 1; r <= REGION_COUNT; r++) { pet.regionJustDone = r, SUYO(regionUntil) = t0 + 60000; cartel(); }
  SUYO(regionUntil) = 0;
  for (int i = 0; i < MED_COUNT; i++) { pet.newMedal = medalBit(i), SUYO(medalUntil) = t0 + 60000; cartel(); }
  pet.newMedal = 0, SUYO(medalUntil) = 0;
  const int racha = pet.streak;
  pet.streak = 365, SUYO(milestoneUntil) = t0 + 60000; cartel();
  pet.streak = racha, SUYO(milestoneUntil) = 0;
  pet.ptLast.cat[PT_CHESS] = 1234, pet.ptLast.cat[PT_SHOP] = 1000, pet.ptLast.cat[PT_FUN] = 234;
  weekUntil = millis() + 1000; cartel(); weekUntil = 0;
}

static void txFicha(const std::vector<int> &dex) {
  const int antes = pet.speciesId;
  cardOpen = true;
  for (int d : dex)
    for (int apodo = 0; apodo < 2; apodo++) {
      pet.speciesId = d;
      strcpy(pet.nick, apodo ? "WWWWWWWWWWW" : "");
      cardPage = 0; ve([] { renderCard(); });
    }
  pet.speciesId = antes, pet.nick[0] = 0;
  pet.streak = 365, pet.bestStreak = 1000;
  for (int n = 0; n < NAT_COUNT; n++) {
    pet.nature = n;
    const uint32_t e = pet.ageMinutes;
    pet.ageMinutes = 1440 * 1234; ve([] { renderCard(); });
    pet.ageMinutes = e;
  }
  for (int v : { 0, 100 }) {
    pet.trAtk = pet.trDef = pet.trSpe = v, pet.weight = v, pet.stepsToday = v * 400;
    cardPage = 1; ve([] { renderCard(); });
  }
  for (int m : { 0, 1 }) {
    pet.medals = m ? 0xFFFFFFFF : 0;
    for (cardPage = 2; cardPage < 4; cardPage++) ve([] { renderCard(); });
  }
  // el progreso, con cada razon para no evolucionar
  cardPage = 4;
  auto prog = [] { ve([] { renderCard(); }); };
  pet.careMistakes = 99;
  pet.speciesId = 1;
  const uint32_t e = pet.ageMinutes;
  for (uint32_t a = 1440, va = 0, dura = 0; dura - va != 5; a++) { pet.ageMinutes = a; pet.levelSpan(va, dura); }  // a cinco minutos del siguiente
  prog();
  for (uint32_t a : { 100u, 1500u, 3000u, 1440u * 4, 1440u * 60 }) { pet.ageMinutes = a; prog(); }
  pet.careMistakes = 0;
  pet.ageMinutes = 1440 * 60;
  pet.trAtk = pet.trDef = pet.trSpe = 100;
  pet.fullness = pet.joy = pet.energy = pet.hygiene = 90; prog();
  pet.fullness = 10; prog();
  pet.fullness = 90, pet.sleeping = true; prog();
  pet.sleeping = false;
  pet.speciesId = 3; prog();
  for (StrId s : { S_FINAL_FORM, S_EVO_BLOCKED, S_EVO_FARM, S_EVO_ASLEEP, S_EVO_READY }) { pageBlank(); setSize(2); setCur(centerX(T(s), 2), 256); printT(T(s)); ve(); }
  pet.ageMinutes = e, pet.speciesId = antes;
  cardOpen = false, cardPage = 0;
  kbOpen = true, strcpy(nameBuf, "WWWWWWWWWWW"), nameLen = 11;
  ve([] { renderKeyboard(); });
  kbOpen = false;
}

static void txAjustes() {
  clockOpen = true;
  for (int v = 0; v < 24; v++) {  // cada pildora, y la hora mas ancha
    tempF = v & 1, clock12 = v & 2, yardView = v & 4, batAlways = v & 8;
    const uint32_t e = pet.lastSeenEpoch;
    pet.lastSeenEpoch = e / 86400 * 86400 + (v % 3 == 0 ? 12 * 3600 + 59 * 60 : v % 3 == 1 ? 13 * 3600 : 0);
    audioSetEnabled(v % 4), audioSetVolume(v % VOL_LEVELS);
    ve([] { renderClock(); });
    pet.lastSeenEpoch = e;
  }
  audioSetEnabled(true);
  clock12 = tempF = batAlways = false, yardView = true;
  for (uint8_t a : { BK_MENU, BK_ASK_SAVE, BK_ASK_RESTORE })
    for (const char *f : { (const char *)nullptr, "12/28" }) { pageBlank(); drawBackupDialog(a, f); ve(); }
  statsOpen = true;
  pet.raisedCount = 999, pet.stepsTotal = 12345678, pet.chessPtsTotal = 123456, pet.funFinds = 12345, pet.bestStreak = 1000;
  ve([] { renderStats(); });
  statsOpen = clockOpen = false;
  ve([] { renderWifiPortal(); });
  pageTitle(T(S_SYNCING), 2, CY - 8); ve();
  pageTitle(T(S_RESTORING), 2, CY - 8); ve();
  // lo de debajo de la version: los mapas de la tarjeta
  for (const char *f : { "trips.bin", "trip09.bin" })
    for (StrId s : { S_TRIP_UPDATE, S_TRIP_MISSING }) {
      const int h = !gCjkFont ? 8 : gLang == LANG_KO ? 16 : 12, y = 423 + h, d = y + h - CY;
      const std::string l = pon(s, f);
      if (textW(l.c_str(), 1) > 2 * (int)sqrtf(231 * 231 - d * d) - 6) continue;  // entonces dice menos (tripFilesLine)
      pageBlank(); gfx->setTextColor(UI_HINT); setSize(1); setCur(centerX(l.c_str(), 1), y); printT(l.c_str()); ve();
    }
  const std::string todos = pon(S_TRIP_PACKS, 10, 10);
  pageBlank(); setSize(1); setCur(centerX(todos.c_str(), 1), 423 + (!gCjkFont ? 8 : gLang == LANG_KO ? 16 : 12)); printT(todos.c_str()); ve();
  // la hora de espera: cada mes y cada dia
  const uint32_t e = pet.lastSeenEpoch;
  for (int k = 0; k < 28; k++) {
    clock12 = k & 1;
    pet.lastSeenEpoch = 1797771600 + 86400 * (k * 13 + k % 7) + k * 3000;
    ve([] { renderStandby(); });
  }
  clock12 = false, pet.lastSeenEpoch = e;
  yardView = true;
}

static void txGranja(const std::vector<int> &dex) {
  farmOpen = true;
  for (int d : dex)
    for (int apodo = 0; apodo < 2; apodo++) {
      FarmEntry &e = const_cast<FarmEntry &>(farmAt(0));
      const FarmEntry antes = e;
      e.speciesId = d, e.shiny = 1;
      strcpy(e.nick, apodo ? "WWWWWWWWWWW" : "");
      farmDetail = 0, farmRecOk = true, farmRec.trAtk = farmRec.trDef = farmRec.trSpe = 100;
      ve([] { renderFarm(); });
      e = antes;
    }
  farmDetail = -1;
  farmDirty = true; ve([] { renderFarm(); });
  for (int d : dex)
    for (int fin = CER_FAREWELL; fin <= CER_COLLECT; fin++) {  // una fila del album
      MemRec r = {};
      r.ver = MEM_REC_VER, r.speciesId = d, r.level = 100, r.shiny = 1, r.endType = fin, r.medals = 0xFFFF;
      r.bornEpoch = r.endEpoch = 1797771600;
      memoirAdd(r);
    }
  MemRec hay;
  CHECK(albumPages() > 1 && memoirGet(0, hay));
  albumOpen = true;
  for (albumPage = 0; albumPage < albumPages(); albumPage++) { farmDirty = true; ve([] { renderAlbum(); }); }
  albumOpen = false, albumPage = 0;
  farmOpen = false;
}

static void txActividades() {
  hubOpen = true;
  ve([] { renderHub(); });
  for (StrId s : { S_NO_PARTNER, S_ASLEEP, S_SICK, S_EVOLVING, S_AWAY, S_TOO_TIRED, S_HUB_SPORTS_HINT }) {
    pageBlank(); hubRow6(HUB_SPORTS, 0xFF2E, SPR_ICON_TROPHY, true, T(S_HUB_SPORTS), T(s)); ve();
  }
  pageBlank(); hubRow6(HUB_FARM, 0xB6F2, SPR_ICON_FARM, true, T(S_HUB_FARM), T(S_NEED_SD)); ve();
  pageBlank(); hubRow6(HUB_FARM, 0xB6F2, SPR_ICON_FARM, true, T(S_HUB_FARM), pon(S_FARM_SUB_FMT, 1025u).c_str()); ve();
  pageBlank(); hubRow6(HUB_GYMS, 0xAEFF, SPR_ICON_GYM, true, T(S_GYMS), pon(S_BADGES_TOTAL_FMT, 72u).c_str()); ve();
  pageBlank(); hubRow6(HUB_MAPBOOK, UI_WHITE, mapbookIcon(), true, T(S_HUB_MAPBOOK), pon(S_STAMPS_TOTAL_FMT, 1027u).c_str()); ve();
  hubOpen = false;
}

static void txTienda() {
  shopOpen = true;
  const PtsWeek w = pet.ptNow;
  const long pts = pet.points;
  for (int lleno = 0; lleno < 2; lleno++) {
    for (int i = 0; i < ITEM_COUNT; i++) pet.bag[i] = lleno ? 99 : 0;
    pet.points = lleno ? 99999 : 0, pet.regionEggs = lleno ? 0x1FF : 0;
    pet.accOwned = lleno ? 0xFF : 0;
    for (auto &c : pet.ptNow.cat) c = lleno ? 1234 : 0;
    for (auto &c : pet.ptLast.cat) c = lleno ? 1234 : 0;
    pet.ptNow.wins = lleno ? 99 : 0;
    for (pet.accWorn = 0; pet.accWorn <= ACC_COUNT; pet.accWorn++) { shopPage = 3, shopDirty = true; ve([] { renderShop(); }); }
    pet.accWorn = 0;
    for (shopPage = 0; shopPage < 5; shopPage++) { shopDirty = true; ve([] { renderShop(); }); }
  }
  pet.ptNow.cat[PT_CHESS] = 60000; shopPage = 4, shopDirty = true; ve([] { renderShop(); });
  pet.ptNow = w;
  Dex criados;  // con todos criados ya no queda huevo raro ni legendario que vender
  memcpy(criados, SUYO(dexReg), sizeof(criados)), memset(SUYO(dexReg), 0xFF, sizeof(criados));
  CHECK(eggSoldOut(ITEM_EGG_LEGEND));
  shopPage = 0; ve([] { renderShop(); });
  memcpy(SUYO(dexReg), criados, sizeof(criados));
  for (int i = 0; i < ITEM_COUNT; i++) { pageBlank(); drawAskBox(T(ITEM_NAME[i]), pon(S_BUY_FOR_FMT, 1000u).c_str()); ve(); }
  for (int i = 0; i < ACC_COUNT; i++) { pageBlank(); drawAskBox(T((StrId)(S_ACC_BOW + i)), pon(S_BUY_FOR_FMT, 1000u).c_str()); ve(); }
  shopOpen = false, shopPage = 0;
  // sin compañero: elegir huevo (con todo y sin nada)
  pet.vacant = true;
  for (int lleno : { 1, 0 }) {
    for (int k = 0; k < EGG_KINDS; k++) pet.bag[eggItem(k)] = lleno ? 99 : 0;
    pet.regionEggs = lleno ? 0x1FF : 0;
    ve([] { render(); });
  }
  pet.vacant = false;
  for (int i = 0; i < ITEM_COUNT; i++) pet.bag[i] = 3;
  pet.points = pts;
}

static void txHuevos(const std::vector<int> &dex) {
  auto pregunta = [](uint8_t que, uint8_t arg) { eggUi = que, eggUiArg = arg, eggUiUntil = millis() + 1000; pageBlank(); drawEggAsk(); ve(); };
  for (int a = 1; a < 4; a++) pregunta(EU_CARD, a);
  for (int k = 0; k <= EGG_REGION; k++) pregunta(EU_LAY, k);
  pregunta(EU_WAKE, 0), pregunta(EU_LAST, 0), pregunta(EU_POTION, 0);
  eggUi = EU_NONE;
  for (int x : { 60, 233, 400 }) {
    pageBlank(); eggSay(T(S_NEST_TAP), x, 300, UI_WHITE); ve();
    for (int d : { 1, 2, 7 }) { pageBlank(); eggSay(pon(S_NEST_DAYS_FMT, d).c_str(), x, 300, UI_WHITE); ve(); }
  }
  pageBlank(); eggsRow(VAC_X, 150, VAC_W, 46); ve();
  for (int d : dex)
    for (int ra = 0; ra < 3; ra++) {
      pageBlank();
      hatchText(dexName(d), 62, 3, UI_WHITE);
      hatchText(T(ra == 0 ? S_RAR_LEGEND : ra == 1 ? S_RAR_RARE : S_RAR_COMMON), 96, 2, UI_WHITE);
      hatchText(T(S_HATCH_NEW), 322, 2, UI_WHITE);
      hatchText(T(S_IS_SHINY), 348, 2, UI_WHITE);
      if (ra) hatchText(pon(S_HATCH_WHY_FMT, dexName(d)).c_str(), 374, 2, UI_WHITE), hatchText(T(S_HATCH_FARM), 400, 2, UI_WHITE);
      ve();
    }
  // el huevo del principio
  for (StrId s : { S_EGG_LEGEND, S_EGG_RARE }) { pageBlank(); setSize(2); setCur(centerX(T(s), 2), 316); printT(T(s)); setCur(centerX(pon(S_POKEDEX_FMT, 1025u).c_str(), 2), 348); printT(pon(S_POKEDEX_FMT, 1025u).c_str()); ve(); }
}

static void txOcio() {
  funOpen = true;
  fnPractice = true;
  for (long p : { 0L, 99999L }) { pet.points = p; fnStage = FN_LIST; ve([] { renderFun(); }); }
  for (fnAct = 0; fnAct < FUN_COUNT; fnAct++) {
    listCands(fnAct);
    fnStage = FN_PICK; ve([] { renderFun(); });
    pageBlank(); drawAskBox(T(FUN_NAME[fnAct]), pon(S_SPEND_Q_FMT, (unsigned)FUN_COST[fnAct]).c_str()); ve();
    for (StrId s : { S_LUCK_WON, S_LUCK_PLAYED, S_LUCK_NONE }) {
      pageBlank(); setSize(3); setCur(centerX(T(FUN_NAME[fnAct]), 3), 30); printT(T(FUN_NAME[fnAct]));
      setSize(2); setCur(centerX(T(s), 2), 66); printT(T(s)); ve();
    }
    static const StrId HACE[FUN_COUNT] = { S_PLANT, S_CAST, S_DIG, S_GO_OUT };
    char b[48];
    costLabel(b, sizeof(b), HACE[fnAct], fnAct);
    pageBlank(); funButton(360, b, UI_BAR_OK); ve();
  }
  pageBlank(); funButton(360, T(S_CLAIM), UI_BAR_OK); ve();
  for (StrId s : { S_BACK_IN_HOUR, S_QUEST_BACK, S_TAP_ROCK, S_WAIT_BITE }) { pageBlank(); setSize(2); setCur(centerX(T(s), 2), 108); printT(T(s)); ve(); }
  for (uint32_t s : { 60u, 59u * 60, 3600u * 23 }) {
    char b[48];
    timeLeftText(b, sizeof(b), s / FUN_DIV);
    pageBlank(); setSize(2); setCur(centerX(b, 2), 108); printT(b); ve();
  }
  fnAct = FUN_FISH, fnStage = FN_PLAY;
  for (uint8_t f : { FS_IDLE, FS_WAIT, FS_BITE }) { fsStage = f; ve([] { renderFun(); }); }
  fsStage = FS_IDLE;
  // el huerto: vacio, creciendo (seco y regado) y maduro
  fnAct = FUN_GARDEN, fnStage = FN_PLAY, fnPractice = false;
  for (int caso = 0; caso < 4; caso++) {
    for (int p = 0; p < GARDEN_PLOTS; p++) plotRef(p) = caso == 0 ? 0 : fnNow() - (caso == 3 ? 86400 * 3 : 60);
    wetRef() = caso == 2 ? 0xFF : 0;
    ve([] { renderFun(); });
    fnStage = FN_LIST; ve([] { renderFun(); }); fnStage = FN_PLAY;
  }
  for (int p = 0; p < GARDEN_PLOTS; p++) plotRef(p) = 0;
  fnPractice = true;
  for (StrId t : { S_LOOT, S_GREAT_CATCH, S_SMALL_CATCH, S_REAP })
    for (int i = 0; i + 1 < ITEM_COUNT; i += 2) {
      fnLootTitle = t, fnLoot.n = 2;
      for (int k = 0; k < 2; k++) fnLoot.item[k] = i + k, fnLoot.qty[k] = 10;
      fnAcc = i / 2 < ACC_COUNT ? i / 2 : 0xFF;
      fnStage = FN_LOOT; ve([] { renderFun(); });
    }
  fnAcc = 0xFF, fnLoot.n = 0, fnStage = FN_LIST, funOpen = fnPractice = false;
}

static void txDeportes(const std::vector<int> &dex) {
  chOpen = true;
  chStage = CH_MENU; ve([] { renderSports(); });
  chStage = CH_WAIT, chT0 = millis(); ve([] { renderSports(); });
  chGym = false, nAth = 3, chPractice = false;
  for (int i = 0; i < 3; i++) athPmd[i] = &pmd;
  for (chEv = 0; chEv < EV_COUNT; chEv++)
    for (size_t k = 0; k < dex.size(); k++) {
      if (chEv && k % 4 != chEv % 4u && k + 1 != dex.size()) continue;  // cada ancho en alguna prueba, y el mayor en todas
      for (int i = 0; i < 3; i++) athName[i] = i ? dexName(dex[k]) : T(S_YOU);
      marks[0] = 123.4f, marks[1] = 200.5f, marks[2] = 300.6f;
      chPlace = 1 + k % 3, chStone = k & 1;
      chStage = CH_READY; ve([] { renderSports(); });
      chStage = CH_COUNT, chT0 = millis(); ve([] { renderSports(); });
      chT0 = millis() - 1900; ve([] { renderSports(); });
      chStage = CH_DONE; ve([] { renderSports(); });
      chStage = CH_PLAY, chT0 = millis(), chTime = 0;
      for (int t = 0; t < 3; t++) {
        chT0 = millis() - (uint32_t)((byTurns() ? turnSecs() * (t + 1) - 0.3f : 1 + t) * 1000);
        ve([] { renderSports(); });
        if (chStage != CH_PLAY) break;
      }
    }
  const int yo = pet.speciesId;
  for (int peor = 0; peor < 2; peor++)  // la ventaja y la desventaja de su tipo
    for (chEv = 0; chEv < EV_COUNT; chEv++)
      for (int d = 1; d <= DEX_COUNT; d++) {
        const float b = typeBonus(chEv, typeOf(d));
        if (peor ? b >= 1 : b <= 1) continue;
        pet.speciesId = d, chStage = CH_READY; ve([] { renderSports(); });
        break;
      }
  pet.speciesId = yo;
  chStage = CH_MENU, chEv = 0, chOpen = false;
}

static void txGimnasios(const std::vector<int> &dex) {
  gymsOpen = true;
  const int antes = pet.speciesId;
  for (int abierto = 0; abierto < 2; abierto++) {
    if (abierto) {
      SUYO(regionsOpen) = REGION_COUNT;
      for (auto &b : SUYO(badges)) b = 0xFF;
    }
    for (gyRegion = 0; gyRegion < REGION_COUNT; gyRegion++) {
      gyStage = GY_LIST; ve([] { renderGyms(); });
      for (int s = 0; s < 13; s++) {
        gyLeague = s >= 8, gySel = gyLeague ? 8 : s, lgMember = gyLeague ? s - 8 : 0;
        gyStage = GY_DETAIL; ve([] { renderGyms(); });
        gyStage = GY_ORDER;
        for (int i = 0; i < 3; i++) gyPerm[i] = foePerm[i] = i, teamDex[i] = 25;
        ve([] { renderGyms(); });
        gyStage = GY_END, gyWon = false, gyWins = 1, gyLost = 2; ve([] { renderGyms(); });
        gyWon = true;
        for (uint8_t st : { COOP_NEW, COOP_HAD, COOP_NOT_YET })
          for (int it = 0; it < (!gyRegion && (s == 0 || s == 12) ? ITEM_COUNT : 1); it++) {
            gyBadgeState = st, gyItem = it, gyPrize = CoopPrize();
            gyPrize.n = 2, gyPrize.item[0] = it, gyPrize.item[1] = (it + 7) % ITEM_COUNT;
            gyPrize.capped = it == 3;
            ve([] { renderGyms(); });
            pageBlank(); drawGymWin(true); ve();
          }
        // una ronda: el lider, el marcador y los nombres
        snprintf(chTitle, sizeof(chTitle), T(S_ROUND_FMT), foeName(), 3u);
        chGym = true, nAth = 2, chEv = s % EV_COUNT;
        const int d = dex[(gyRegion * 13 + s) % dex.size()];
        athPmd[0] = athPmd[1] = &pmd;
        athName[0] = athName[1] = dexName(d);
        marks[0] = 123.4f, marks[1] = 200.5f;
        chStage = CH_READY; ve([] { renderSports(); });
        chStage = CH_DONE, chRoundWon = s & 1; ve([] { renderSports(); });
        chGym = false, chStage = CH_MENU;
      }
    }
    gyRegion = 0, gyLeague = false, gySel = 0;
  }
  // por que no se puede retar, debajo del boton
  for (StrId s : { S_NO_PARTNER, S_ASLEEP, S_SICK, S_EVOLVING, S_AWAY, S_TOO_TIRED, S_REGION_LOCKED, S_LEAGUE_LOCKED, S_GYM_TRIED, S_GYM_NEED_BADGE, S_NEED_FARM2, S_FARM_EMPTY }) {
    pageBlank(); gfx->setTextColor(UI_BAR_BAD); setSize(2); setCur(centerX(T(s), 2), 360); printT(T(s)); ve();
  }
  for (int f : { -1, 0 }) { gyFriend = f; gyFriendAth.dex = 4; openTeam(); ve([] { renderGyms(); }); }
  gyFriend = 0, gyStage = GY_WAIT, gyWaitAt = millis(); ve([] { renderGyms(); });
  gyFriend = -1, gyStage = GY_LIST, gyRegion = 0, gyWon = false, gymsOpen = false;
  pet.speciesId = antes;
}

static void txPokedex(const std::vector<int> &dex) {
  galleryOpen = true;
  for (int faciles = 0; faciles < 2; faciles++) {
    const auto antes = pet.easyRegions;
    pet.easyRegions = faciles;
    for (int todo = 0; todo < 2; todo++) {
      galleryShowAll = todo;
      for (galleryRegion = 0; galleryRegion < REGION_COUNT; galleryRegion++) {
        galleryGrid = false, galleryDirty = true; ve([] { renderGallery(); });
        galleryGrid = true, galleryPage = 0, galleryDirty = true; ve([] { renderGallery(); });
      }
    }
    const auto abiertas = SUYO(regionsOpen);  // y con las demas cerradas
    SUYO(regionsOpen) = 1, galleryShowAll = galleryGrid = false;
    for (galleryRegion = 0; galleryRegion < REGION_COUNT; galleryRegion++) ve([] { renderGallery(); });
    SUYO(regionsOpen) = abiertas;
    pet.easyRegions = antes;
  }
  galleryRegion = 0, galleryGrid = false;
  for (int d : dex) { galleryDetail = d; ve([] { renderGallery(); }); }
  for (int d = 1; d <= DEX_COUNT; d += 37) { galleryDetail = d; ve([] { renderGallery(); }); }
  galleryDetail = 0, galleryShowAll = false, galleryOpen = false;
}

static void txMapas() {
  mapbookOpen = true;
  mbStage = MB_MAP;
  const auto abiertas = SUYO(regionsOpen);
  for (int todas : { 1, 0 }) {
    if (!todas) SUYO(regionsOpen) = 1;
    for (mbZone = 0; mapbookZone(mbZone); mbZone++) ve([] { renderMapbook(); });
  }
  SUYO(regionsOpen) = abiertas;
  mbZone = 0;
  if (!mbCards) mbCards = (int16_t *)ps_malloc(TRAVEL_MAX * sizeof(int16_t));
  mbCardN = 0;
  for (int i = 0; i < TRAVEL_MAX; i++)
    if (travelPlace(i)) mbCards[mbCardN++] = i;
  CHECK(mbCardN >= (getenv("TEXTO_MAPAS") ? 200 : 0));
  for (int i = 0; i < mbCardN; i++) {  // el rotulo de la postal y la tarjeta de llegada, con cada nombre
    const TripName tn = tripName(mbCards[i], gLang);
    pageBlank();
    nameFont(&tn);
    const int ts = textW(tn.s, 3) <= 280 ? 3 : 2, pw = min(max((int)textW(tn.s, ts) + 40, 200), 320);
    gfx->fillRoundRect(CX - pw / 2, 342, pw, 50, 14, UI_WHITE);
    setSize(ts); setCur(centerX(tn.s, ts), ts == 3 ? 355 : 359); printT(tn.s);
    nameFont(nullptr);
    ve();
    tripNow = mbCards[i], tripAsk = TA_CARD, gWxForce = 1 + i % 6, gPhase = i / 6 % 3;
    pageBlank(); drawTripAsk(); ve();
  }
  mbStage = MB_CARD;
  for (mbCard = 0; mbCard < mbCardN; mbCard += 40) { mbLoaded = TRAVEL_HOME; ve([] { renderMapbook(); }); }
  mbStage = MB_MAP, mbCard = 0;
  mapbookOpen = false;
  gWxForce = -1, tripNow = TRAVEL_HOME;
  const uint32_t e = pet.lastSeenEpoch;
  for (uint8_t a : { TA_GO, TA_HOME, TA_BACK })
    for (int h : { 3, 13 }) { pet.lastSeenEpoch = e / 86400 * 86400 + h * 3600; tripAsk = a; pageBlank(); drawTripAsk(); ve(); }
  pet.lastSeenEpoch = e / 86400 * 86400 + 3 * 3600;  // al amanecer
  tripNow = mbCards[0], tripAsk = TA_CARD, gPhase = PH_TWILIGHT, gWxForce = WX_CLEAR; pageBlank(); drawTripAsk(); ve();
  gPhase = PH_DAY, tripNow = TRAVEL_HOME, gWxForce = -1;
  pet.lastSeenEpoch = e, tripAsk = TA_NONE;
}

static void txAmigos(const std::vector<int> &dex) {
  linkOpen = true;
  auto caja = [](const std::string &a, const std::string &b) { pageBlank(); drawAskBox(a.c_str(), b.c_str()); ve(); };
  auto panel = [](const char *a, const char *b, const char *g) { pageBlank(); lkPanel(a, b, g); ve(); };
  ve([] { renderLink(); });
  for (int d : dex)
    for (int c = 0; c < 6; c++) {
      LinkPeer p = {}, yo = {};
      while (!linkPeerSameMajor(yo)) yo.major++;
      p.species = d, p.fr = -1, p.major = yo.major + (c == 0), p.rssi = c == 1 ? -90 : -40;
      if (c > 1) p.fr = 0, p.fstate = c == 2 ? LFS_OK : c == 3 ? LFS_LOST : 0;
      if (c == 5) p.fr = -1;
      pageBlank(); lkRow(0, p); ve();
    }
  for (int f = 0; f < linkFriendCount(); f++) {
    const char *n = friendName(f);
    caja(n, T(S_LINK_REPAIR_Q));
    for (StrId s : { S_LINK_ASK2, S_LINK_ASKED2 }) caja(pon(S_LINK_ASK_FMT, n), T(s));
    panel(pon(S_LINK_DONE_FMT, n).c_str(), T(S_LINK_CODE_HINT), "0888");
    fpFi = f, fpStage = FP_MENU; pageBlank(); ve([] { renderFriendMenu(); gfx->flush(); });
    pageBlank();
    fpMenuRow(FPM_PLAY, UI_WHITE, SPR_ICON_PLAY, true, S_FR_PLAY, T(S_FR_PLAY_SUB)), fpMenuRow(FPM_GIFT, UI_WHITE, SPR_ICON_CANDY, true, S_FR_GIFT, T(S_FR_GIFT_SUB));
    fpMenuRow(FPM_TRADE, UI_WHITE, SPR_ICON_FARM, true, S_FR_TRADE, T(S_FR_TRADE_SUB)), fpMenuRow(FPM_RACE, UI_WHITE, SPR_ICON_TROPHY, true, S_FR_RACE, T(S_FR_RACE_SUB));
    fpMenuRow(FPM_GYM, UI_WHITE, SPR_ICON_GYM, true, S_FR_GYM, T(S_FR_GYM_SUB)); ve();
    for (int i = 0; i < ITEM_COUNT; i++) caja(pon(S_FR_GIFT_IN_FMT, n), pon(S_FR_GIFT_IN2_FMT, T(ITEM_NAME[i])));
    for (int e = 0; e < EV_COUNT; e++) caja(pon(S_FR_RACE_IN_FMT, n), pon(S_FR_GO_Q_FMT, T(EV_NAME[e])));
    for (int r = 0; r < REGION_COUNT; r++)
      for (int g = 0; g < 9; g++) caja(pon(S_FR_GYM_IN_FMT, n), pon(S_FR_GO_Q_FMT, fpLeaderName(r, g)));
    for (int d : dex) caja(pon(S_FR_TRADE_IN_FMT, n), std::string(dexName(d)) + " " + pon(S_LVL_FMT, 100u));
    muFi = f;
    friendsOpen = true, linkOpen = false;
    muStage = MU_FRIEND; ve([] { renderFriends(); });
    // mi nombre en la lista, y el teclado: vacio (en gris, el que queda) y lleno
    CHECK(linkSetMyName(linkFriendAt(f).name));
    muStage = MU_LIST; ve([] { renderFriends(); });
    for (int e : { MU_MYNAME, MU_NICK })
      for (const char *t : { "", "WWWWWWWWWWW" }) {
        snprintf(nameBuf, sizeof(nameBuf), "%s", t), nameLen = strlen(nameBuf), muStage = e;
        ve([] { renderFriends(); });
      }
    CHECK(linkSetMyName(""));
    muStage = MU_FRIEND;
    muAsk = true, muKind = MT_VISIT; ve([] { renderFriends(); });
    muAsk = false;
    // el correo abierto: cada frase y cada regalo
    mv.on = true, mv.phase = MV_OPEN, mv.invite = false, mv.m.from = linkFriendAt(f).pid;
    for (int k = 0; k < MAIL_PHRASES; k++) { mv.m.type = MT_CARD, mv.m.phrase = k; pageBlank(); drawMailPanel(); ve(); }
    for (int k = 0; k < ITEM_COUNT; k++) { mv.m.type = MT_GIFT, mv.m.item = k, mv.m.qty = 10; pageBlank(); drawMailPanel(); ve(); }
    mv.m.type = MT_VOICE, mv.m.qty = 10; pageBlank(); drawMailPanel(); ve();
    // la pagina de la voz: lista, hablando y por mandar
    muStage = MU_VOICE, vzHayUltimo = true;
    for (int e : { VZ_READY, VZ_REC, VZ_REVIEW }) { vzSt = e; ve([] { renderFriends(); }); }
    vzSt = VZ_READY, vzHayUltimo = false, muStage = MU_FRIEND;
    for (auto &s : { std::string(T(S_VZ_HOLD)), pon(S_ML_ONWAY_FMT, 8u) }) { pageBlank(); hubRow(MUR_VOICE, 0xAEFF, SPR_ICON_FUN, true, T(S_VZ_TITLE), s.c_str()); ve(); }
    mv.m.type = MT_CARD, mv.invite = true;
    for (int m : { GS_STAY, GS_NIGHT, GS_WORK })
      for (int si = 0; si < 2; si++) { mv.m.gx = m, muDeclineAsk = si; pageBlank(); drawMailPanel(); ve(); }
    muDeclineAsk = false;
    // de estancia: lo que dice la fila de invitar, y donde esta el mio
    for (int d : dex) {
      std::vector<std::string> dicen{ pon(S_G_STAYING_FMT, dexName(d)), pon(S_G_AT_FMT, dexName(d), 23u), pon(S_G_TRAVEL_FMT, dexName(d)), pon(S_G_LATE_FMT, n),
        pon(S_G_WAIT_FMT, n, 23u), pon(S_G_AGAIN_FMT, 23u), pon(S_G_DECLINED_FMT, n), T(S_G_READY), T(S_ML_READY), T(S_ML_NEED_MEET), pon(S_ML_ONWAY_FMT, 8u) };
      for (auto &s : dicen) {
        pageBlank(); hubRow(MUR_GUEST, 0xAEFF, SPR_ICON_PLAY, true, T(S_G_INVITE), s.c_str()); ve();
        pageBlank(); hubRow(1, 0xB6F2, SPR_ICON_PLAY, true, n, s.c_str()); ve();
      }
      caja(pon(S_G_GO_FMT, dexName(d), n), pon(S_G_TOMORROW_FMT, 23u));
      caja(pon(S_ML_VISIT_Q_FMT, n), dexName(d));
      caja(pon(S_ML_CARRIES_FMT, dexName(d)), T(S_ML_SEND_Q));
      pageBlank(); fpTradeCard(CX - 96, nullptr); ve();
    }
    for (StrId s : { S_G_TODAY_FMT, S_G_TOMORROW_FMT, S_G_LATER_FMT }) caja(pon(S_G_ASK_FMT, n), pon(s, 23u));
    mv.on = mv.invite = false;
    friendsOpen = false, linkOpen = true;
  }
  friendsOpen = true;
  for (int e = MU_LIST; e <= MU_GUESTSWAP; e++)
    for (int pag = 0; pag < 2 && e != MU_FRIEND; pag++) { muStage = e, muPage = pag; ve([] { renderFriends(); }); }  // si esa pagina no hay, vuelve a la 0
  muStage = MU_LIST, muPage = 0, friendsOpen = false;
  for (int i = 0; i < ITEM_COUNT; i++) caja(T(ITEM_NAME[i]), T(S_FR_GIFT_Q));
  for (StrId s : { S_LINK_WAIT_YES, S_FR_GIFT_WAIT, S_FR_WAIT_FRIEND, S_FR_LOST, S_LINK_SAID_NO, S_LINK_FULL, S_LINK_FAIL }) panel(nullptr, T(s), nullptr);
  for (StrId s : { S_FR_RUN, S_FR_CATCH, S_FR_DANCE, S_FR_HIFIVE }) { pageBlank(); fpLabel(T(s), T(S_FR_HIFIVE_HINT)); ve(); }
  // regalar, fotos y cambiar
  for (int lleno : { 0, 1 }) {
    for (int i = 0; i < ITEM_COUNT; i++) pet.bag[i] = lleno ? 99 : 0;
    ve([] { renderFriendGift(); gfx->flush(); });
    ve([] { renderFriendPhotos(); gfx->flush(); });
  }
  ve([] { renderFriendTradePick(); gfx->flush(); });
  ve([] { renderFriendTrade(millis()); gfx->flush(); });
  for (int d : dex) {  // las dos fichas y los botones
    PetRec r;
    pet.exportRec(r), r.speciesId = d, r.nick[0] = 0;
    fpTr.mineLen = fpTr.theirLen = sizeof(r), memcpy(fpTr.mineRec, &r, sizeof(r)), memcpy(fpTr.theirRec, &r, sizeof(r));
    fpTr.st = TR_PAIR;
    for (int ya : { 0, 1 }) { fpTr.iOk = ya; ve([] { renderFriendTrade(millis()); gfx->flush(); }); }
  }
  fpTr = Trade();
  for (StrId s : { S_NO_SPRITES, S_LOAD_SPRITES }) { pageBlank(); setSize(2); setCur(centerX(T(s), 2), PET_CY); printT(T(s)); ve(); }
  linkOpen = false;
}

static void txInicio() {
  const bool antes = pet.vacant;
  ve([] { renderStarterSelect(); });
  starterAskRestore = true; ve([] { renderStarterSelect(); }); starterAskRestore = false;
  pet.vacant = antes;
}

static void txDescanso() {
  // ajustes con el candado en verde (temporizador en marcha)
  CHECK(playTimerStart(30, 30, millis(), rtcEpoch()));
  clockOpen = true;
  ve([] { renderClock(); });
  clockOpen = false;
  // teclado numerico: elegir, repetir, entrar, y cada mensaje de error
  for (uint8_t m : { PIN_SET1, PIN_SET2, PIN_ENTER }) {
    for (StrId msg : { STR_COUNT, S_PT_MISMATCH, S_PT_WRONG, S_PT_WAIT, S_PT_OTHER }) {
      ptPinMode = m;
      ptPinLen = msg == STR_COUNT ? 4 : 0;
      ptPinMsg = msg;
      ve([] { renderRestUi(); });
    }
  }
  ptPinMode = PIN_NONE;
  ptPinMsg = STR_COUNT;
  // pagina de los padres: parado (con "Ahora", minutos, horas y horas+min) y en marcha (con boton de parar)
  ptParentOpen = true;
  CHECK(playTimerStop());
  for (int pi : { 0, 5, 7, 8, 11 }) {
    for (int ri : { 0, 3, 5, 6, 10 }) {
      ptPlayIdx = pi;
      ptRestIdx = ri;
      ve([] { renderRestUi(); });
    }
  }
  CHECK(playTimerStart(90, 60, millis(), rtcEpoch()));
  ve([] { renderRestUi(); });
  ptParentOpen = false;
  // pantalla de descanso: minutos (<= 60), horas+min (> 60) y horas exactas
  for (uint16_t mins : { 45u, 135u, 720u }) {
    CHECK(playTimerStart(0, mins, millis(), rtcEpoch()));
    playTimerTick(millis() + 1000, rtcEpoch() + 1, false);
    CHECK(restActive());
    ve([] { renderRest(); });
  }
  CHECK(playTimerStop());
  ptPlayIdx = 5;
  ptRestIdx = 3;
}

static void todosLosTextos(int lang) {
  Placa p;
  // tres amigos: el nombre mas largo que cabe, el de fabrica y uno en chino
  const char *NOMBRE[] = { "WWWWWWWWWWWWWWWW", "Trainer", "小明小明小" };
  for (int i = 0; i < 3; i++) {
    LinkFriend f = {};
    f.ver = 2, f.pid = 100 + i, f.pairedAt = f.seenAt = 1797771600;
    strcpy(f.name, NOMBRE[i]);
    auto *b = (const uint8_t *)&f;
    p.nvs["link"]["f" + std::to_string(i)].assign(b, b + sizeof(f));
  }
  // los mapas de verdad, si estan hechos (tools/trip_pack.py): sus nombres; si no, los de la placa
  if (const char *dir = getenv("TEXTO_MAPAS"))
    for (const char *n : { "trips.bin", "trip01.bin", "trip02.bin", "trip03.bin", "trip04.bin", "trip05.bin", "trip06.bin" }) {
      std::ifstream f(std::string(dir) + "/" + n, std::ios::binary);
      guarda(p, std::string("/mons/") + n, Raw(std::istreambuf_iterator<char>(f), {}));
    }
  p.enciende([lang] {
    conDos(25, 4);
    for (int d : { 1, 7, 150 }) mete(d);
    setLang((Lang)lang), applyLangFont();
    CHECK_EQ((int)linkFriendCount(), 3);
    const std::vector<int> dex = deCadaAncho();
    CHECK(dex.size() >= 3);
    const auto t0 = clock();
    auto paso = [&](const char *q) { if (getenv("TEXTO_T")) fprintf(stderr, "%s %d ms\n", q, (int)((clock() - t0) / (CLOCKS_PER_SEC / 1000))); };
    txAvisos(dex); paso("avisos");
    txFrases(); paso("frases");
    txPrincipal(dex); paso("principal");
    txFicha(dex); paso("ficha");
    txAjustes(); paso("ajustes");
    txActividades(); txTienda(); paso("tienda");
    txHuevos(dex); txOcio(); paso("ocio");
    txDeportes(dex); paso("deportes");
    txGimnasios(dex); paso("gimnasios");
    txPokedex(dex); paso("pokedex");
    txMapas(); paso("mapas");
    txAmigos(dex); paso("amigos");
    txGranja(dex); txInicio(); txDescanso(); paso("granja");
    // y no se ha quedado ninguna sin mirar: estas no las usa nadie, y las otras dos salen sin amigos o sin recuerdos (textos.nada)
    CHECK_EQ(textosFaltan({ S_LANG_LABEL, S_QUEST_BUSY, S_LINK_NOBODY, S_ML_NO_FRIENDS, S_ALBUM_EMPTY }), std::string());
  });
}
TEST(textos, en) { todosLosTextos(LANG_EN); }
TEST(textos, zh) { todosLosTextos(LANG_ZH); }
TEST(textos, es) { todosLosTextos(LANG_ES); }
TEST(textos, fr) { todosLosTextos(LANG_FR); }
TEST(textos, de) { todosLosTextos(LANG_DE); }
TEST(textos, it) { todosLosTextos(LANG_IT); }
TEST(textos, pt) { todosLosTextos(LANG_PT); }
TEST(textos, ja) { todosLosTextos(LANG_JA); }
TEST(textos, ko) { todosLosTextos(LANG_KO); }
TEST(textos, ru) { todosLosTextos(LANG_RU); }
TEST(textos, nl) { todosLosTextos(LANG_NL); }
TEST(textos, nada) {  // sin amigos y sin recuerdos
  Placa p;
  p.enciende([] {
    conDos(25, 4);
    for (int l = 0; l < LANG_COUNT; l++) {
      setLang((Lang)l), applyLangFont();
      gTextosVistos.clear();
      friendsOpen = true, muStage = MU_LIST; ve([] { renderFriends(); }); friendsOpen = false;
      farmOpen = albumOpen = true; ve([] { renderAlbum(); }); farmOpen = albumOpen = false;
      for (StrId s : { S_ML_NO_FRIENDS, S_ALBUM_EMPTY }) CHECK(gTextosVistos.count(T(s)) == 1);
    }
  });
}
TEST(textos, a_su_altura) {  // en todas las letras, el centro de lo pintado cae donde el de una mayuscula latina: ni alto ni bajo en su boton
  Placa p;
  p.enciende([] {
    conDos(25, 4);
    for (int l = 0; l < LANG_COUNT; l++) {
      setLang((Lang)l), applyLangFont();
      const char *s = l == LANG_ZH ? "中国" : l == LANG_JA ? "まほ" : l == LANG_KO ? "농장" : l == LANG_RU ? "ФЕРМА" : "HOLA";
      for (int n = 1; n <= 4; n++) {
        pageBlank(); setSize(n); setCur(100, 200); printT(s); gfx->flush();
        for (auto &t : gVolcado)
          if (t.que == Pintado::TEXTO) CHECK_MSG(abs(t.y0 + t.y1 - (400 + 7 * n - 1)) <= n + 1, std::to_string(l) + " a " + std::to_string(n) + ": " + donde(t));
      }
    }
  });
}
TEST(textos, la_estrecha) {  // lo que no cabe a tamaño 2 se estrecha sin bajar de alto, y ninguna letra toca a la siguiente
  Placa p;
  p.enciende([] {
    conDos(25, 4);
    const int W = 121;  // la casilla de la tienda
    for (Lang l : { LANG_EN, LANG_RU }) {
      setLang(l), applyLangFont();
      const std::string letra = l == LANG_RU ? "М" : "M";  // de lado a lado de su sitio
      const int entero = l == LANG_RU ? 10 : 12, minimo = l == LANG_RU ? 9 : 8, letras = (W - 1) / minimo;
      for (int n = W / entero; n <= letras + 1; n++) {
        std::string s;
        for (int i = 0; i < n; i++) s += letra;
        for (int centro = 0; centro < 2; centro++) {
          pageBlank(); gfx->setTextColor(UI_INK);
          centro ? fitText(s.c_str(), 233, 200, W, 2) : fitLeft(s.c_str(), 150, 200, W, 2);
          gfx->flush();
          const Pintado *t = nullptr;
          for (auto &q : gVolcado) if (q.que == Pintado::TEXTO) t = &q;
          CHECK(t);
          if (!t) continue;
          const std::string caso = std::to_string(l) + " de " + std::to_string(n) + " " + donde(*t);
          CHECK_MSG(t->s == s && t->x1 - t->x0 < W, caso);
          CHECK_MSG((t->y1 - t->y0 >= 11) == (n <= letras), caso);
          CHECK_MSG(centro ? abs(t->x0 + t->x1 - 466) <= 3 : t->x0 == 150, caso);
          if (n > letras) continue;  // ya a tamaño 1
          int huecos = 0;  // columnas en blanco: una o mas entre cada dos letras
          bool antes = true;
          for (int x = t->x0; x <= t->x1; x++) {
            bool blanca = true;
            for (int y = t->y0; y <= t->y1; y++) blanca &= gfx->getFramebuffer()[y * LCD_WIDTH + x] != UI_INK;
            huecos += blanca && !antes, antes = blanca;
          }
          CHECK_MSG(huecos >= n - 1, caso + " huecos " + std::to_string(huecos));
        }
      }
    }
    // las rusas de cinco columnas (Ш, Ж, Ы...) ya iban pegadas a tamaño 2: ninguna pisa a la siguiente. Pintadas de una en una
    // en su sitio dan la misma tinta que juntas: si dos se pisaran, faltaria
    setLang(LANG_RU), applyLangFont();
    auto tinta = [] {
      gfx->flush();
      int n = 0;
      for (int i = 0; i < LCD_WIDTH * LCD_HEIGHT; i++) n += gfx->getFramebuffer()[i] == UI_INK;
      return n;
    };
    for (StrId s : { S_ITEM_SHINY_CANDY, S_ITEM_EGG_REGION, S_ITEM_POTION_END, S_ITEM_POTION_HATCH, S_ACC_WITCH }) {
      const std::string t = T(s);
      pageBlank(); gfx->setTextColor(UI_INK);
      const int fondo = tinta();
      fitLeft(t.c_str(), 150, 200, W, 2);
      const int juntas = tinta() - fondo;
      int sueltas = 0;
      for (size_t i = 0, k; i < t.size(); i += k) {
        k = (uint8_t)t[i] >= 0xC0 ? 2 : 1;
        pageBlank(); setSize(2); setCur(150, 200); printT(t.substr(i, k).c_str());
        sueltas += tinta() - fondo;
      }
      CHECK_MSG(juntas == sueltas, t + ": " + std::to_string(juntas) + " de " + std::to_string(sueltas));
    }
    // y despues, la letra de siempre
    setLang(LANG_EN), applyLangFont();
    pageBlank(); setSize(2); setCur(100, 200); printT("MMMM"); gfx->flush();
    for (auto &q : gVolcado) if (q.que == Pintado::TEXTO) CHECK_EQ(q.x1 - q.x0 + 1, 46);
  });
}
