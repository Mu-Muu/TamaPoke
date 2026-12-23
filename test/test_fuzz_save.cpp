// pruebas al azar: save (fuzz.h). Una partida de verdad (pet.cpp y blobsafe.cpp) con cosas que pasan jugando, y en
// medio cortes de luz, sitio lleno, escrituras y lecturas que fallan y reinicios
#include "fuzz.h"
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include <algorithm>
#include <map>
#include "../blobsafe.h"
#include "../dex.h"
#include "../regions.h"
#define private public  // para mirar tambien lo que no enseña (el huevo, los dias de cada premio)
#include "../pet.h"
#undef private

typedef std::map<int16_t, PetRec> Granja;  // la SD: cada ficha se escribe entera
#define EMPIEZA (1767614400UL + 9 * 3600)

struct Mundo {
  Pet p;
  Granja sd;
  uint32_t hora = EMPIEZA, act = 0;  // act: gUpdateAt, que es de todos
  uint8_t reg[PET_DEX_BYTES] = {}, regShiny[PET_DEX_BYTES] = {};  // guardado(): la pokedex escrita, sin lo que load() añade
};

static bool hayAlguien(const Pet &p) { return p.speciesId >= 1 && !p.vacant; }
static bool hayHuevo(const Pet &p) { return p.isEgg() && !p.vacant; }
static int enNido(const Pet &p) { int n = 0; for (auto &e : p.nest) n += e.ready != 0; return n; }

static void marcaGranja(Pet &p, const Granja &sd, uint8_t *shiny = nullptr) {
  memset(p.farmReg, 0, sizeof(p.farmReg));
  for (auto &f : sd) {
    const int i = f.first - 1;
    p.farmReg[i >> 3] |= 1 << (i & 7);
    if (shiny && f.second.shiny) shiny[i >> 3] |= 1 << (i & 7);
  }
}

static bool gSinEscribir;  // desde que se encendio, algo no se pudo escribir: lo guardado puede ir por detras de la partida
// lo que hace setup(): si algo no se lee, es ahora
static void enciende(Mundo &m) {
  gSinEscribir = false;
  blobRepair();
  m.p = Pet();
  gUpdateAt = 0;
  m.p.begin();
  uint8_t shiny[PET_DEX_BYTES] = {};
  marcaGranja(m.p, m.sd, shiny);
  m.p.farmLoaded(shiny);
  const uint32_t visto = m.p.savedEpoch();
  m.p.syncClock(m.hora > visto ? m.hora : visto);
  m.act = gUpdateAt;
}

// lo que hay guardado, leido sin tocarlo
static Mundo guardado(const Granja &sd, uint32_t hora) {
  const MockNvs n = mockNvsCopy();
  const uint32_t act = gUpdateAt;
  Mundo m;
  m.sd = sd;
  m.hora = hora;
  blobRepair();
  Preferences pr;
  pr.begin("tamapoke", true);
  pr.getBytes("dexreg", m.reg, sizeof(m.reg));
  pr.getBytes("dexsh", m.regShiny, sizeof(m.regShiny));
  pr.end();
  gUpdateAt = 0;
  m.p.begin();
  m.act = gUpdateAt;
  m.p.lastSeenEpoch = m.p.savedEpoch();
  gUpdateAt = act;
  mockNvsPaste(n);
  return m;
}

// ---------- la granja, en el orden de farm_ui.ino y eggs.ino ----------
static bool alaGranja(Mundo &m, const PetRec &r) {
  if (r.speciesId < 1 || r.speciesId > PET_DEX_MAX) return false;  // como farmPut
  if (!m.p.frozen) m.sd[r.speciesId] = r;
  m.p.farmReg[(r.speciesId - 1) >> 3] |= 1 << ((r.speciesId - 1) & 7);
  return true;
}
static void deLaGranja(Mundo &m, int16_t dex) {
  if (!m.p.frozen) m.sd.erase(dex);
  m.p.farmReg[(dex - 1) >> 3] &= ~(1 << ((dex - 1) & 7));
}
static bool otroIgual(Mundo &m, const PetRec &r) {
  return m.p.inFarm(r.speciesId) && !(m.sd.count(r.speciesId) && sameMon(m.sd[r.speciesId], r));
}
static void seVa(Mundo &m, bool despedida) {
  if (m.p.isEgg() || m.p.ceremony) return;
  PetRec r;
  m.p.exportRec(r);
  if (otroIgual(m, r)) return;
  if (!alaGranja(m, r)) return;
  if (despedida) m.p.startFarewell();
  else m.p.startCollect();
}
static void saca(Mundo &m, uint32_t cual) {
  if (m.sd.empty() || m.p.ceremony || !m.p.canTakeFromFarm()) return;
  auto it = m.sd.begin();
  std::advance(it, cual % m.sd.size());
  const int16_t dex = it->first;
  const PetRec sale = it->second;
  if (!m.p.vacant) {
    PetRec cur;
    m.p.exportRec(cur);
    if (sameMon(cur, sale)) return deLaGranja(m, dex);
    if (cur.speciesId != dex && otroIgual(m, cur)) return;
    if (!alaGranja(m, cur)) return;
    m.p.importRec(sale);
    if (cur.speciesId != dex) deLaGranja(m, dex);
    return;
  }
  m.p.importRec(sale);
  deLaGranja(m, dex);
}
static void abre(Mundo &m, int i) {
  PetRec bebe, antes;
  if (m.p.hatchNest(i, bebe, antes) != NEST_OK) return;
  bool cambia = true;
  if (antes.speciesId >= 1) {
    if (m.p.inFarm(antes.speciesId)) cambia = m.sd.count(antes.speciesId) && sameMon(m.sd[antes.speciesId], antes);
    if (!alaGranja(m, cambia ? antes : bebe)) return;
  }
  m.p.commitHatch(i, bebe, cambia);
}

// ---------- lo que puede pasar ----------
enum {
  A_COME, A_JUEGA, A_BANO, A_CHUCHE, A_ENFERMA, A_MEDICINA, A_COMPRA, A_COMPRA2, A_POCION, A_FRUTA, A_PEZ, A_PERLA, A_MENTA,
  A_CARAMELO, A_MEGA, A_HUEVO, A_HUEVO2, A_PREMIO, A_INCUBA, A_ABRE, A_ABRE2, A_EVOLUCIONA, A_DIA, A_DIA2, A_HIERBA, A_PASOS, A_HOCKEY,
  A_CASA, A_GIMNASIO, A_LIGA, A_EQUIPO, A_COSECHA, A_LLEGA, A_FAVORITO, A_AMIGO, A_COMPLEMENTO, A_PONERSE, A_PLANTA, A_RECOGE,
  A_SALE, A_VUELVE, A_REGALO, A_NOMBRE, A_MINUTOS, A_DESPIDE, A_GUARDA, A_SUELTA, A_SACA, A_SACA2, A_TOCA, A_TOCA2, A_INICIAL,
  A_FACILES, A_REGION, A_CARICIA, A_LUZ, A_AJEDREZ, A_VISTO, A_PIEDRA, A_NADA, A_CUANTAS
};
static void hazlo(Mundo &m, int a, uint32_t v) {
  Pet &p = m.p;
  switch (a) {
    case A_COME: p.feed(); break;
    case A_JUEGA: p.play(); break;
    case A_BANO: p.clean(); break;
    case A_CHUCHE: p.feedCandy(); break;
    case A_ENFERMA: if (hayAlguien(p)) p.sick = true, p.markDirty(); break;
    case A_MEDICINA: p.giveMedicine(); break;
    case A_COMPRA: case A_COMPRA2: p.buy(SHOP_LIST[v % SHOP_COUNT]); break;
    case A_POCION: p.usePotion(v % 3 == 0 ? ITEM_POTION_STR : v % 3 == 1 ? ITEM_POTION_SPD : ITEM_POTION_END); break;
    case A_FRUTA: p.eatFruit(ITEM_FRUIT_STA + v % 4); break;
    case A_PEZ: p.eatFish(); break;
    case A_PERLA: p.usePearl(); break;
    case A_MENTA: p.useMint(); break;
    case A_CARAMELO: p.useShinyCandy(); break;
    case A_MEGA: p.useMegaStone(); break;
    case A_HUEVO: case A_HUEVO2: p.layEgg(v % EGG_KINDS); break;
    case A_PREMIO: p.layRegionEgg(); break;
    case A_INCUBA: p.useHatchPotion(v % NEST_MAX); break;
    case A_ABRE: case A_ABRE2: abre(m, v % NEST_MAX); break;
    case A_EVOLUCIONA:
      if (!hayAlguien(p)) break;
      p.fullness = p.joy = p.energy = p.hygiene = 100;
      if (p.ageMinutes < p.evoAgeNeeded() && v % 2) p.ageMinutes = p.evoAgeNeeded();
      p.evolve();
      break;
    case A_DIA: case A_DIA2:
      m.hora += 86400 * (1 + (v % 4) * (v % 3));
      p.setClock(m.hora);
      p.openDay(true);
      break;
    case A_HIERBA: { GrassPrize g; p.collectGrass(g); break; }
    case A_PASOS: p.addSteps(500 + v % 9000); break;
    case A_HOCKEY: p.hockey(v % 40); break;
    case A_CASA: p.reward(v % 100); break;
    case A_GIMNASIO: { uint8_t g = v % 8, it; if (p.startGym(0, g)) p.winGym(0, g, it); break; }
    case A_LIGA: if (p.startLeague(0)) p.winLeague(0); break;
    case A_EQUIPO: p.takeCoopPrize(v % 5 == 0, v % 7 == 0); break;
    case A_COSECHA: { uint8_t pts, it; p.farmHarvest(m.sd.size() * 3, pts, it); break; }
    case A_LLEGA: {  // un intercambio: a la granja, y a la pokedex
      const int16_t d = 1 + v % 300;
      if (p.ownsSpecies(d) || DEX_TBL[d].rarity == R_NONE) break;
      PetRec r = {};
      r.ver = PET_REC_VER, r.speciesId = d, r.shiny = v % 3 == 0, r.bornEpoch = m.hora + v, r.ageMinutes = v % 9000;
      r.geneAtk = 90 + v % 21, r.geneDef = 90 + v / 21 % 21, r.geneSpe = 95, r.fullness = r.joy = r.energy = r.hygiene = 90;
      if (alaGranja(m, r)) p.registerSpecies(d, r.shiny), p.markDirty();
      break;
    }
    case A_FAVORITO: p.setFav(1 + v % 1025, v % 4); break;
    case A_AMIGO: { uint8_t b[PET_DEX_BYTES] = {}; b[v % 100] = 1 << (v % 8); p.addFriendDex(b, sizeof(b)); break; }
    case A_COMPLEMENTO: p.buyAccessory(v % ACC_COUNT); break;
    case A_PONERSE: p.wearAccessory(v % ACC_COUNT); break;
    // fun.ino: doPlant, gardenTap, doQuest y questTap
    case A_PLANTA: if (!p.plotAt[v % 3] && p.spend(5)) p.plotAt[v % 3] = m.hora, p.plotWet &= ~(1 << v % 3), p.markDirty(); break;
    case A_RECOGE: if (p.plotAt[v % 3]) p.plotAt[v % 3] = 0, p.plotWet &= ~(1 << v % 3), p.give(ITEM_FRUIT_STA + v % 4, 2), p.markDirty(); break;
    case A_SALE: if (!p.questEnd && hayAlguien(p) && p.spend(20)) p.questEnd = m.hora + 3600, p.questDex = p.speciesId, p.markDirty(); break;
    case A_VUELVE:
      if (!p.questEnd || m.hora < p.questEnd) break;
      p.questEnd = 0;
      p.give(ITEM_FRUIT_GOLD, 1);
      if (v % 2) p.accOwned |= 1 << v % ACC_COUNT;
      p.markDirty();
      break;
    case A_REGALO: p.give(v % ITEM_COUNT, 1 + v % 3); break;
    case A_NOMBRE: { char n[12]; snprintf(n, sizeof(n), "n%u", v % 90); if (hayAlguien(p)) p.rename(n); break; }
    case A_MINUTOS: for (uint32_t i = 0; i <= v % 9; i++) p.lastTick -= PET_TICK_MS; p.update(millis()); break;
    case A_DESPIDE: seVa(m, true); break;
    case A_GUARDA: seVa(m, false); break;
    case A_SUELTA: if (v % 4 == 0) p.release(); break;
    case A_SACA: case A_SACA2: saca(m, v); break;
    case A_TOCA: case A_TOCA2: if (!p.starterPick) for (int i = 0; i < 3; i++) p.eggTap(); break;
    case A_INICIAL: if (p.awaitingStarter()) p.chooseStarter(v % 3 == 0 ? 1 : v % 3 == 1 ? 4 : 7); break;
    case A_FACILES: p.setEasyRegions(v % 2); break;
    case A_REGION:  // la ultima que le faltaba de una region llega de un intercambio
      if (p.starterPick) break;
      for (int d = REGIONS[v % 3].first; d <= REGIONS[v % 3].last; d++)
        if (!p.ownsSpecies(d) && DEX_TBL[d].rarity != R_NONE) {
          PetRec r = {};
          r.ver = PET_REC_VER, r.speciesId = d, r.bornEpoch = m.hora, r.geneAtk = r.geneDef = r.geneSpe = 100;
          if (alaGranja(m, r)) p.registerSpecies(d, false), p.markDirty();
          break;
        }
      break;
    case A_CARICIA: p.caress(); break;
    case A_LUZ: p.toggleLight(); break;
    case A_AJEDREZ: p.earn(v % 9, PT_CHESS); p.chessPtsTotal += v % 9; p.chessMedals(v % 2, false); break;
    case A_VISTO: p.giftSeen(); break;
    case A_PIEDRA: p.grantSportsStone(); break;
  }
  p.flushSave();
  if (p.ceremony) {  // acaba la ceremonia y queda el hueco
    mockAdvanceMillis(CEREMONY_MS + 1);
    p.lastTick = millis();
    p.update(millis());
  }
}

// ---------- las reglas ----------
static bool dentro(const uint8_t *a, const uint8_t *b, size_t n) {  // todo lo de a sigue en b
  for (size_t i = 0; i < n; i++) if (a[i] & ~b[i]) return false;
  return true;
}
static bool mismo(const PetRec &a, const PetRec &b) {  // el individuo, aunque haya evolucionado
  return a.bornEpoch == b.bornEpoch && a.geneAtk == b.geneAtk && a.geneDef == b.geneDef && a.geneSpe == b.geneSpe;
}
static bool entero(const PetRec &a, const PetRec &b) {  // y sin haber perdido lo suyo
  return mismo(a, b) && b.shiny >= a.shiny && b.ageMinutes >= a.ageMinutes && b.evoCount >= a.evoCount && b.trAtk >= a.trAtk &&
         b.trDef >= a.trDef && b.trSpe >= a.trSpe && !(a.medals & ~b.medals) && (!a.nick[0] || b.nick[0]);
}
static bool esta(const PetRec &r, const Mundo &m, bool cuida = true) {
  PetRec c;
  if (hayAlguien(m.p)) {
    m.p.exportRec(c);
    if (cuida ? entero(r, c) : mismo(r, c)) return true;
  }
  for (auto &f : m.sd) if (cuida ? entero(r, f.second) : mismo(r, f.second)) return true;
  return false;
}
// algo que se cobra una vez, cobrado
static bool cobrado(const Mundo &a, const Mundo &c) {
  const Pet &x = a.p, &y = c.p;
  if (y.eggDay != x.eggDay || c.act != a.act || y.stoneDay != x.stoneDay || y.grassDay != x.grassDay || y.grassWeek != x.grassWeek ||
      y.grassMonth != x.grassMonth || y.harvestDay != x.harvestDay || y.regionDone != x.regionDone || y.leagueWon != x.leagueWon ||
      y.coopCount != x.coopCount || y.coopDay != x.coopDay || memcmp(y.badges, x.badges, sizeof(x.badges)))
    return true;
  if (y.stepsDay == x.stepsDay && y.stepPts > x.stepPts) return true;
  if (y.hockeyDay == x.hockeyDay && y.hockeyPts > x.hockeyPts) return true;
  if (y.rewardDay == x.rewardDay && y.rewardPts > x.rewardPts) return true;
  for (int i = 0; i < GARDEN_PLOTS; i++) if (x.plotAt[i] && !y.plotAt[i]) return true;
  return x.questEnd && !y.questEnd;
}
static bool gastado(const Mundo &a, const Mundo &c) {
  if (c.p.points < a.p.points || (a.p.regionEggs & ~c.p.regionEggs) || enNido(c.p) < enNido(a.p) || (a.p.starterPick && !c.p.starterPick)) return true;
  for (int i = 0; i < ITEM_COUNT; i++) if (c.p.bag[i] < a.p.bag[i]) return true;
  return false;
}

// lo gastado o cobrado por esto (de r0 a r1) ha quedado guardado: con algo pendiente de antes, sin sitio, lo demas no cuenta
static bool suyo(const Mundo &r0, const Mundo &r1, const Mundo &c) {
  const Pet &x = r0.p, &z = r1.p, &y = c.p;
  auto q = [](auto de, auto a, auto queda) { return de != a && queda == a; };
  if (q(x.eggDay, z.eggDay, y.eggDay) || q(r0.act, r1.act, c.act) || q(x.stoneDay, z.stoneDay, y.stoneDay) || q(x.grassDay, z.grassDay, y.grassDay) ||
      q(x.grassWeek, z.grassWeek, y.grassWeek) || q(x.grassMonth, z.grassMonth, y.grassMonth) || q(x.harvestDay, z.harvestDay, y.harvestDay) ||
      q(x.regionDone, z.regionDone, y.regionDone) || q(x.leagueWon, z.leagueWon, y.leagueWon) || q(x.coopCount, z.coopCount, y.coopCount) ||
      q(x.stepPts, z.stepPts, y.stepPts) || q(x.hockeyPts, z.hockeyPts, y.hockeyPts) || q(x.rewardPts, z.rewardPts, y.rewardPts) ||
      q(x.questEnd, z.questEnd, y.questEnd) || q(x.regionEggs, z.regionEggs, y.regionEggs) || q(x.starterPick, z.starterPick, y.starterPick) ||
      q(enNido(x), enNido(z), enNido(y)) || (memcmp(x.badges, z.badges, sizeof(x.badges)) && !memcmp(y.badges, z.badges, sizeof(x.badges))))
    return true;
  for (int i = 0; i < GARDEN_PLOTS; i++) if (q(x.plotAt[i], z.plotAt[i], y.plotAt[i])) return true;
  for (int i = 0; i < ITEM_COUNT; i++) if (z.bag[i] < x.bag[i] && y.bag[i] == z.bag[i]) return true;
  return z.points < x.points && y.points == z.points;
}

// a: lo guardado antes; r0 y r1: la partida antes y despues de hacerlo (entero); c: lo que ha quedado guardado
static std::string mira(const Mundo &a, const Mundo &r0, const Mundo &r1, const Mundo &c, bool acaba) {
  const Pet &x = a.p, &p0 = r0.p, &p1 = r1.p, &y = c.p;
  // 1: nadie desaparece
  PetRec r = {};
  if (hayAlguien(x)) {
    x.exportRec(r);
    PetRec e = {};
    if (hayAlguien(p0)) p0.exportRec(e);
    const bool otro = gSinEscribir && hayAlguien(p0) && !mismo(r, e) && esta(e, c, false);  // lo guardado era medio del de antes
    if (!acaba && !otro && !esta(r, c, false)) return "falta el compañero";
    const bool viejo = gSinEscribir && mismo(r, e) && !entero(r, e);
    if (!acaba && !otro && !viejo && !esta(r, c)) return "al compañero le falta algo suyo";
  }
  // si es el mismo que el compañero (un corte al guardarlo), vale cualquiera de las dos copias
  for (auto &f : a.sd) if (!esta(f.second, c, !(hayAlguien(x) && mismo(f.second, r)))) return "falta uno de la granja";
  if (hayHuevo(x) && y.vacant && !hayAlguien(p0) && !(gSinEscribir && p0.vacant)) return "falta el huevo de la pantalla";
  if (!gSinEscribir && hayAlguien(x) && hayHuevo(y)) return "un huevo de la nada";
  if (!gSinEscribir && hayHuevo(x) && hayHuevo(y) && !x.starterPick && (y.eggTarget != x.eggTarget || y.eggShiny != x.eggShiny) && !c.sd.count(x.eggTarget)) return "el huevo es otro";
  // 8: lo que solo crece
  uint8_t reg[PET_DEX_BYTES], shiny[PET_DEX_BYTES];  // con los de la granja, que farmLoaded apunta al arrancar
  memcpy(reg, y.dexReg, sizeof(reg)), memcpy(shiny, y.dexShinyReg, sizeof(shiny));
  for (auto &f : c.sd) {
    const int i = f.first - 1;
    reg[i >> 3] |= 1 << (i & 7);
    if (f.second.shiny) shiny[i >> 3] |= 1 << (i & 7);
  }
  if (!dentro(a.reg, reg, sizeof(reg))) return "falta algo de la pokedex";
  if (!dentro(a.regShiny, shiny, sizeof(shiny))) return "falta algo de la pokedex shiny";
  if (!dentro(x.dexFriend, y.dexFriend, sizeof(x.dexReg))) return "falta algo de la pokedex de amigos";
  if (!dentro(p1.favReg, x.favReg, sizeof(x.favReg)) ? false : memcmp(p0.favReg, p1.favReg, sizeof(x.favReg)) == 0 && memcmp(x.favReg, y.favReg, sizeof(x.favReg))) return "cambian los favoritos";
  if (!dentro(x.badges, y.badges, sizeof(x.badges)) || (x.leagueWon & ~y.leagueWon)) return "falta una medalla de gimnasio";
  if (x.accOwned & ~y.accOwned) return "falta un complemento";
  if (x.regionDone & ~y.regionDone) return "una region completa ya no lo esta";
  if (y.totalMedals < x.totalMedals || y.bestStreak < x.bestStreak || (y.raisedCount < x.raisedCount && x.raisedCount > 1) || y.stepsTotal < x.stepsTotal || y.chessPtsTotal < x.chessPtsTotal || y.funFinds < x.funFinds)
    return "baja una cuenta de siempre";
  if (y.vacant && y.speciesId >= 1) return "hueco y compañero a la vez";
  auto es = [&](const Pet &q) { return hayAlguien(q) && q.speciesId == y.speciesId && q.bornEpoch == y.bornEpoch && q.geneAtk == y.geneAtk && q.geneDef == y.geneDef && q.geneSpe == y.geneSpe; };
  if (!gSinEscribir && hayAlguien(x) && hayAlguien(y) && !es(x) && !es(p0) && !es(p1)) return "un compañero mezcla de dos";
  for (int r = 0; r < REGION_COUNT; r++) {
    bool toda = !(y.regionDone & (1 << r));
    for (int d = REGIONS[r].first; toda && d <= REGIONS[r].last; d++) toda = y.isRegistered(d) || DEX_TBL[d].rarity == R_NONE;
    if (toda) return "region completa sin su premio";
  }
  // 4 y 5: si algo se ha gastado o cobrado, lo que se ganaba a cambio esta
  if (!gastado(a, c) && !cobrado(a, c)) return "";
  if (gSinEscribir && !suyo(r0, r1, c)) return "";
  if (!gastado(r0, c) && !cobrado(r0, c)) return "";  // solo se ha guardado lo que quedo pendiente de antes, sin sitio
  const char *que = gastado(a, c) ? "gastado y sin " : "cobrado y sin ";
  auto falta = [&](const std::string &s) { return que + s; };
  // o ha subido lo mismo, o ya esta guardado tal cual (lo de antes pudo quedar pendiente, sin sitio)
  if (p1.points > p0.points && y.points != p1.points && y.points - x.points < p1.points - p0.points) return falta("los puntos");
  for (int i = 0; i < ITEM_COUNT; i++)
    if (p1.bag[i] > p0.bag[i] && y.bag[i] != p1.bag[i] && y.bag[i] - x.bag[i] < p1.bag[i] - p0.bag[i]) return falta("el objeto " + std::to_string(i));
  if (p1.accOwned & ~p0.accOwned & ~y.accOwned) return falta("el complemento");
  for (int i = 0; i < GARDEN_PLOTS; i++) if (!p0.plotAt[i] && p1.plotAt[i] && !y.plotAt[i]) return falta("lo plantado");
  if (!p0.questEnd && p1.questEnd && (!y.questEnd || y.questDex != p1.questDex)) return falta("la expedicion");
  if (p1.regionEggs & ~p0.regionEggs & ~y.regionEggs) return falta("el huevo de region");
  if (enNido(p1) > enNido(p0) && enNido(y) < enNido(p1) && enNido(y) <= enNido(x)) return falta("el huevo del nido");
  for (int i = 0; i < NEST_MAX; i++)
    if (p0.nest[i].ready && p1.nest[i].ready && p1.nest[i].ready < p0.nest[i].ready && y.nest[i].ready > p1.nest[i].ready) return falta("el dia menos del huevo");
  if (enNido(p1) < enNido(p0) && enNido(y) < enNido(x)) {
    PetRec b;
    p1.exportRec(b);
    const bool nuevo = hayAlguien(p1) && !esta(b, r0, false);
    if (nuevo && !esta(b, c, false)) return falta("el bebe");
    if (r1.sd.size() > c.sd.size()) return falta("el bebe de la granja");
  }
  if (!gSinEscribir && p0.starterPick && !p1.starterPick && !y.starterPick && hayHuevo(y) && y.eggTarget != p1.eggTarget) return falta("el inicial que eligio");
  if (p0.vacant && hayHuevo(p1) && !(hayHuevo(y) && y.eggTarget == p1.eggTarget && y.eggShiny == p1.eggShiny)) return falta("el huevo de la pantalla");
  if (hayAlguien(p0) && hayAlguien(p1) && p0.bornEpoch == p1.bornEpoch && p0.geneAtk == p1.geneAtk) {
    if ((p1.trAtk > p0.trAtk && y.trAtk < p1.trAtk) || (p1.trDef > p0.trDef && y.trDef < p1.trDef) || (p1.trSpe > p0.trSpe && y.trSpe < p1.trSpe)) return falta("la capacidad");
    if (p1.shiny && !p0.shiny && !y.shiny) return falta("el shiny");
    if (p1.nature != p0.nature && y.nature != p1.nature) return falta("el caracter");
    if (p1.megaUntil > p0.megaUntil && y.megaUntil != p1.megaUntil) return falta("la megaevolucion");
    if (p0.sick && !p1.sick && y.sick) return falta("la cura");
  }
  return "";
}

// ---------- las claves, una a una ----------
static const char *const CLAVES[] = {
  "init", "full", "joy", "ene", "hyg", "poop", "sick", "memb", "vac", "bag", "pts", "potx", "updat", "eggday", "eggtop", "rgdone", "ezreg", "rgopen",
  "rgegg", "born", "stp", "stpd", "stpp", "mega", "stoned", "grd", "grw", "grm", "gymb", "gyml", "gymt", "leagt", "coopd", "coopn", "stpj", "nat",
  "acco", "accw", "asl", "nap", "gtk", "lvf", "hday", "evoc", "evob", "raised", "stpt", "chst", "plot", "plotw", "qend", "qdex", "frday", "frcnt",
  "chday", "chwin", "chseen", "funf", "ptwk", "ptwl", "hkday", "hkmin", "hkpts", "rwday", "rwpts", "ptrep", "sickm", "wgt", "gatk", "gdef", "gspe",
  "tatk", "tdef", "tspe", "shy", "eshy", "stpk", "dexsh", "dexfr", "fav", "age", "dexn", "eggT2", "crack", "mist", "sleep", "lend", "seen", "dexreg",
  "strk", "bstrk", "cday", "bond", "medal", "tmedal", "mstone", "nick", "nest" };
#define NUM_CLAVES (sizeof(CLAVES) / sizeof(CLAVES[0]))
static std::vector<uint8_t> valor(const MockNvs &n, const std::string &k) {
  auto s = n.find("tamapoke");
  if (s == n.end()) return {};
  auto i = s->second.find(k);
  return i == s->second.end() ? std::vector<uint8_t>() : i->second;
}
// lo que es del compañero: si ya es otro, lo que no se leyo del de antes se puede escribir
static const char DEL_COMPA[] = " dexn vac eggT2 stpk eshy born mega nat lvf evoc evob gatk gdef gspe tatk tdef tspe shy age mist bond medal nick "
                                "full joy ene hyg poop sick memb gtk sickm wgt crack sleep asl nap ";
static bool delCompa(const std::string &k) { return strstr(DEL_COMPA, (" " + k + " ").c_str()); }
// arrancar no cambia nada de lo que hay (2 y 3); x: lo que quedaba al apagarse. Puede faltar un bloque, si esta su copia
static std::string igual(const MockNvs &x, const Mundo &m) {
  const MockNvs y = mockNvsCopy();
  const std::vector<uint8_t> seen = valor(x, "seen");
  uint32_t visto = 0;
  if (seen.size() == 4) memcpy(&visto, seen.data(), 4);
  if (visto && m.hora >= visto + 120) return "";  // el tiempo que ha estado apagada: cambia lo suyo
  for (const char *k : CLAVES) {
    const std::vector<uint8_t> v = valor(x, k), w = valor(y, k), copia = valor(x, std::string("~") + k);
    if (v == w || (v.empty() && copia == w)) continue;
    if (v.empty() && copia.empty() && valor(x, "dexn").empty()) continue;  // aun no habia partida entera
    if (!strcmp(k, "ptwk") || !strcmp(k, "ptwl") || !strcmp(k, "ptrep") || !strcmp(k, "seen")) continue;  // cambia de semana solo
    if (!strcmp(k, "raised") || !strcmp(k, "dexreg") || !strcmp(k, "dexsh")) continue;  // la siembra: lo mira mira()
    if (!strcmp(k, "dexn") && m.p.vacant) continue;
    const std::vector<uint8_t> vac = valor(x, "vac");
    if (delCompa(k) && strcmp(k, "vac") && !vac.empty() && vac[0]) continue;  // no hay nadie: es lo que quedo del que se fue
    if ((!strcmp(k, "rgdone") || !strcmp(k, "rgegg") || !strcmp(k, "pts")) && valor(x, "rgdone") != valor(y, "rgdone")) continue;  // y su premio
    if (!strcmp(k, "eggT2") && m.p.inFarm((int16_t)(v[0] | v[1] << 8))) continue;  // farmLoaded: ese ya esta en la granja
    return std::string("al arrancar cambia ") + k;
  }
  return "";
}

// ---------- una tanda ----------
static MockNvs gRica;  // una partida con de todo, hecha una vez
static Granja gRicaSd;
static void rica() {
  if (!gRica.empty()) return;
  mockNvsReset();
  Mundo m;
  randomSeed(77);
  enciende(m);
  m.p.chooseStarter(4);
  for (int i = 0; i < 3; i++) m.p.eggTap();
  m.p.openDay(true);
  for (int16_t d : { 1, 7, 25, 133, 150, 16, 129 }) hazlo(m, A_LLEGA, d - 1 + 300 * 21);
  for (int d = 1; d <= 145; d++) m.p.registerSpecies(d, d % 9 == 0);
  for (int i = 0; i < ITEM_COUNT; i++) m.p.give(i, 3);
  m.p.addPoints(2000);
  m.p.layEgg(EGG_RARE);
  m.p.rename("luz");
  hazlo(m, A_DIA, 3);
  gRica = mockNvsCopy();
  gRicaSd = m.sd;
}

enum { F_NADA, F_REINICIA = 7, F_CORTE, F_CORTE2, F_CORTE3, F_LLENO, F_ESCRIBE, F_LEE, F_LEE2, F_NOABRE };
#define FALLOS 16
static std::string tanda(const FuzzSteps &s, bool lecturas) {
  mockNvsFail(nullptr, 0), mockNvsCutAt(0), mockNvsFull(false), mockNvsCap(0);
  mockSetMillis(1000);
  rica();
  Mundo m;
  if (s[0] % 4) mockNvsPaste(gRica), m.sd = gRicaSd, m.hora = EMPIEZA + 86400;
  else mockNvsReset();
  randomSeed(s[0]);
  enciende(m);
  std::string mal;
  std::map<std::string, std::vector<uint8_t>> tapadas;  // sin leer en este arranque: no se pueden tocar
  std::map<int, uint32_t> dado;  // lo de una vez al dia, ya cobrado y guardado: su dia
  auto otraVez = [&](int acc, const Mundo &r0, const Mundo &a, const Mundo &c) {
    if (acc != A_HIERBA && acc != A_PIEDRA && acc != A_COSECHA) return false;
    if (acc == A_HIERBA) acc = 100 + r0.p.grassReady();  // el del mes, el de la semana y el del dia, cada uno el suyo
    int n = c.p.points - a.p.points;
    for (int i = 0; i < ITEM_COUNT; i++) n += c.p.bag[i] - a.p.bag[i];
    const uint32_t dia = m.hora / 86400;
    if (n > 0 && !gSinEscribir && dado.count(acc) && dado[acc] == dia) return true;
    const Pet &p = a.p, &y = c.p;  // lo de esto: otra cosa pudo quedar pendiente de antes
    if (acc == A_COSECHA ? y.harvestDay != p.harvestDay : acc == A_PIEDRA ? y.stoneDay != p.stoneDay
        : y.grassDay != p.grassDay || y.grassWeek != p.grassWeek || y.grassMonth != p.grassMonth) dado[acc] = dia;
    return false;
  };
  auto suelta = [&](const Pet &antes) {
    if (hayAlguien(antes) == hayAlguien(m.p) && antes.vacant == m.p.vacant && antes.bornEpoch == m.p.bornEpoch && antes.geneAtk == m.p.geneAtk && antes.geneDef == m.p.geneDef) return;
    for (auto t = tapadas.begin(); t != tapadas.end();) t = delCompa(t->first) ? tapadas.erase(t) : std::next(t);
  };
  for (size_t i = 0; i < s.size() && mal.empty(); i++) {
    const uint32_t x = s[i], v = (x >> 6) & 0xff, q = x >> 18;
    int f = (x >> 14) % FALLOS;
    if (!lecturas && f >= F_LEE) f = F_CORTE;
    const Mundo a = guardado(m.sd, m.hora);
    if (f == F_REINICIA || f >= F_LEE) {  // apagar y encender, y a veces algo no se lee
      const MockNvs antes = mockNvsCopy();
      const char *k = CLAVES[q % NUM_CLAVES];
      const int veces = (q >> 7) % 3 == 0 ? 1 : (q >> 7) % 3 == 1 ? 3 : 1000;
      if (f == F_NOABRE) mockNvsFail("tamapoke", veces);
      else if (f >= F_LEE) mockNvsFail((q >> 9) & 1 ? k : (std::string("?") + k).c_str(), veces);
      randomSeed(x);
      enciende(m);
      const bool nada = mockNvsFails() == 0;
      mockNvsFail(nullptr, 0);
      mal = igual(antes, m);
      tapadas.clear();
      if (!nada && veces == 1000 && f != F_NOABRE && !(a.p.vacant && delCompa(k))) tapadas[k] = valor(antes, k);
      if (a.p.isEgg() && hayAlguien(m.p)) suelta(a.p);  // ha nacido al encender
      if (mal.empty()) mal = mira(a, m, m, guardado(m.sd, m.hora), false);
      if (!mal.empty()) return mal + (f == F_NOABRE ? " (no se abre)" : f >= F_LEE ? std::string(" (no se lee ") + k + ")" : "");
    }
    const int acc = x & 63;
    const bool acaba = acc == A_SUELTA;
    const Mundo r0 = m;
    const uint32_t ms = millis();
    if (f >= F_CORTE && f <= F_CORTE3) {
      const MockNvs antes = mockNvsCopy();
      Mundo r1 = m;
      randomSeed(x);
      hazlo(r1, acc, v);
      const MockNvs luego = mockNvsCopy();
      r1.act = gUpdateAt;
      mockNvsPaste(antes);
      gUpdateAt = m.act;
      mockSetMillis(ms);
      randomSeed(x);
      mockNvsCutAt(1 + q % 24);
      bool corta = false;
      try { hazlo(m, acc, v); } catch (MockCut &) { corta = true; }
      mockNvsCutAt(0);
      const MockNvs queda = mockNvsCopy();
      const bool se = gSinEscribir;
      if (corta && (q >> 9) % 4 == 0) {  // y otra vez al encender
        mockNvsCutAt(1 + (q >> 5) % 5);
        Mundo otro = m;
        try { enciende(otro); } catch (MockCut &) {}
        mockNvsCutAt(0);
      }
      if (corta) enciende(m), tapadas.clear(), mal = igual(queda, m);
      gSinEscribir = se;
      m.act = gUpdateAt;
      if (mal.empty()) mal = mira(a, r0, r1, guardado(m.sd, m.hora), acaba);
      if (!mal.empty()) return mal + " (accion " + std::to_string(acc) + ", corte)";
      if (otraVez(acc, r0, a, guardado(m.sd, m.hora))) return "cobrado dos veces (accion " + std::to_string(acc) + ", corte)";
      if (corta) gSinEscribir = false;
      suelta(r0.p);
      continue;
    }
    gSinEscribir |= f == F_LLENO || f == F_ESCRIBE;
    if (f == F_LLENO) mockNvsFull(true);
    // sacar a uno de la granja sin poder escribir sus datos: lo tiene que mirar farm_ui.ino, no la partida
    if (f == F_ESCRIBE && acc != A_SACA && acc != A_SACA2) mockNvsFail((std::string("+") + CLAVES[q % NUM_CLAVES]).c_str(), 1000);
    randomSeed(x);
    hazlo(m, acc, v);
    m.act = gUpdateAt;
    mockNvsFull(false);
    mockNvsFail(nullptr, 0);
    const Mundo c = guardado(m.sd, m.hora);
    mal = mira(a, r0, m, c, acaba);
    if (!mal.empty()) return mal + " (accion " + std::to_string(acc) + (f == F_LLENO ? ", lleno)" : f == F_ESCRIBE ? std::string(", no se escribe ") + CLAVES[q % NUM_CLAVES] + ")" : ")");
    if (otraVez(acc, r0, a, c)) return "cobrado dos veces (accion " + std::to_string(acc) + ")";
    suelta(r0.p);
    // y sin fallos, lo que hay en la pokedex esta escrito
    if (!gSinEscribir && !m.p.frozen && !m.p.aMedias() && !m.p.prefs.sinLeer("dexsh") &&
        (!dentro(m.p.dexReg, c.reg, sizeof(c.reg)) || !dentro(m.p.dexShinyReg, c.regShiny, sizeof(c.reg))))
      return "la pokedex no se guarda (accion " + std::to_string(acc) + ")";
    for (auto &t : tapadas)
      if (t.first != "seen" && valor(mockNvsCopy(), t.first) != t.second) return "se pisa sin haberla leido: " + t.first + " (accion " + std::to_string(acc) + ")";
  }
  return mal;
}

TEST(fuzz_save, jugar_con_cortes_y_sin_sitio) {
  fuzz("save", 150, 40, [](const FuzzSteps &s) { return tanda(s, false); });
}
TEST(fuzz_save, jugar_con_lecturas_que_fallan) {
  fuzz("save", 150, 40, [](const FuzzSteps &s) { return tanda(s, true); });
}

// ---------- cada error encontrado, con sus pasos justos ----------
static bool bien(const std::string &mal, const char *donde, int n) {
  if (!mal.empty()) printf("    %s %d: %s\n", donde, n, mal.c_str());
  return mal.empty();
}
static void limpia() { mockNvsFail(nullptr, 0), mockNvsCutAt(0), mockNvsFull(false), mockNvsCap(0); }
// la partida con de todo, encendida; quien: con ese compañero en vez del suyo
static Mundo conDeTodo(int16_t quien = 0) {
  limpia();
  rica();
  mockNvsPaste(gRica);
  Mundo m;
  m.sd = gRicaSd;
  m.hora = EMPIEZA + 86400;
  randomSeed(5);
  enciende(m);
  if (quien) m.p.speciesId = quien, m.p.save();
  return m;
}
// hace una cosa y se va la luz en cada una de sus escrituras
static void conCortes(Mundo ini, int acc, uint32_t v) {
  const MockNvs n = mockNvsCopy();
  const Mundo a = guardado(ini.sd, ini.hora);
  Mundo r1 = ini;
  randomSeed(9);
  hazlo(r1, acc, v);
  r1.act = gUpdateAt;
  int cortes = 0;
  for (bool corta = true; corta; cortes++) {
    corta = false;
    mockNvsPaste(n);
    gUpdateAt = ini.act;
    Mundo m = ini;
    randomSeed(9);
    mockNvsCutAt(cortes + 1);
    try { hazlo(m, acc, v); } catch (MockCut &) { corta = true; }
    mockNvsCutAt(0);
    if (corta) enciende(m);
    CHECK(bien(mira(a, ini, r1, guardado(m.sd, m.hora), false), "corte", cortes + 1));
  }
  CHECK(cortes > 1);  // algo se ha guardado
}
// hace una cosa y no cabe ningun bloque, o no se deja escribir esa clave
static void sinEscribir(int acc, uint32_t v, const char *clave = nullptr) {
  Mundo m = conDeTodo();
  const Mundo a = guardado(m.sd, m.hora), r0 = m;
  if (clave) mockNvsFail(clave, 1000);
  else mockNvsFull(true);
  randomSeed(9);
  hazlo(m, acc, v);
  m.act = gUpdateAt;
  limpia();
  CHECK(bien(mira(a, r0, m, guardado(m.sd, m.hora), false), "sin escribir", acc));
}

TEST(fuzz_save, lo_que_no_se_lee_al_arrancar_no_se_pisa) {
  for (const char *k : CLAVES) {
    conDeTodo();
    const MockNvs n = mockNvsCopy();
    mockNvsFail(k, 1000000);
    Mundo m;
    m.sd = gRicaSd, m.hora = EMPIEZA + 86400;
    enciende(m);
    hazlo(m, A_COME, 0);
    hazlo(m, A_CASA, 9);
    m.p.save();
    limpia();
    CHECK(bien(valor(mockNvsCopy(), k) == valor(n, k) ? "" : k, "se pisa", 0));
  }
}
TEST(fuzz_save, un_fallo_de_una_vez_se_vuelve_a_leer) {
  for (const char *k : { "pts", "bag", "dexn", "gatk", "nick", "nest", "init" }) {
    const Mundo bueno = conDeTodo();
    mockNvsFail(k, 1);
    Mundo m;
    m.p.begin();
    CHECK_EQ(mockNvsFails(), 1);
    CHECK_EQ((int)m.p.speciesId, (int)bueno.p.speciesId);
    CHECK_EQ(m.p.points, bueno.p.points);
    CHECK(!memcmp(m.p.bag, bueno.p.bag, sizeof(m.p.bag)));
    CHECK(!m.p.aMedias());
    limpia();
  }
}
TEST(fuzz_save, si_no_se_abre_no_es_una_partida_nueva) {
  Mundo m = conDeTodo();
  const MockNvs n = mockNvsCopy();
  mockNvsFail("tamapoke", 1000000);
  enciende(m);
  hazlo(m, A_INICIAL, 1);
  for (int i = 0; i < 9; i++) hazlo(m, A_TOCA, 0);
  limpia();
  hazlo(m, A_COMPRA, 0);
  hazlo(m, A_SACA, 0);
  m.p.save();
  CHECK(mockNvsCopy() == n);
  for (auto &f : gRicaSd) CHECK(m.sd.count(f.first) && mismo(f.second, m.sd[f.first]));  // la granja, igual
  enciende(m);  // y al siguiente arranque sigue ahi
  CHECK_EQ((int)m.p.speciesId, 4);
}
// aunque una clave no se lea nunca, se juega: se guarda lo demas y se puede cambiar de compañero
TEST(fuzz_save, con_una_clave_rota_para_siempre_se_sigue_jugando) {
  for (const char *k : { "pts", "bag", "nest", "accw", "full", "strk" }) {
    Mundo m = conDeTodo();
    mockNvsFail(k, 1000000);
    enciende(m);
    m.p.joy = 10;
    hazlo(m, A_JUEGA, 0);
    hazlo(m, A_MINUTOS, 5);
    m.p.save();
    const uint32_t edad = m.p.ageMinutes;
    enciende(m);
    CHECK_EQ((int)m.p.speciesId, 4);
    CHECK_EQ(m.p.ageMinutes, edad);
    CHECK(m.p.joy > 10);
    hazlo(m, A_SACA, 0);
    enciende(m);
    CHECK_EQ((int)m.p.speciesId, 1);
    CHECK(m.sd.count(4) == 1);
    limpia();
  }
}
// ni la mochila y los puntos se quedan sin guardar porque no quepa algo que va suelto
TEST(fuzz_save, lo_que_va_suelto_y_no_cabe_no_para_a_lo_demas) {
  for (const char *k : { "+dexsh", "+fav", "+strk", "+full" }) {
    Mundo m = conDeTodo();
    mockNvsFail(k, 1000000);
    m.p.dexShinyReg[3] ^= 1, m.p.favReg[3] ^= 1, m.p.streak++, m.p.fullness = 33;
    m.p.give(ITEM_MINT, 1);
    m.p.points += 7;
    const uint8_t menta = m.p.bag[ITEM_MINT];
    const int32_t puntos = m.p.points;
    m.p.save();
    CHECK(mockNvsFails() > 0);
    limpia();
    enciende(m);
    CHECK_EQ((int)m.p.bag[ITEM_MINT], (int)menta);
    CHECK_EQ((int)m.p.points, (int)puntos);
  }
}
// pero la medicina no se gasta si la cura no se guarda
TEST(fuzz_save, sin_guardar_la_cura_no_se_gasta_la_medicina) {
  Mundo m = conDeTodo();
  m.p.sick = true;
  m.p.save();
  const uint8_t habia = m.p.bag[ITEM_MEDICINE];
  mockNvsFail("+sick", 1000);
  m.p.giveMedicine();
  m.p.save();
  limpia();
  enciende(m);
  CHECK(m.p.sick);
  CHECK_EQ((int)m.p.bag[ITEM_MEDICINE], (int)habia);
}
// el huevo no lleva guardado lo que evoluciono el de antes: con un corte al nacer se lo quedaba el nuevo
TEST(fuzz_save, el_huevo_no_hereda_evoluciones) {
  Mundo m = conDeTodo();
  m.p.evoCount = 2, m.p.evoBoost = true;
  m.p.save();
  m.p.newEgg();
  enciende(m);
  CHECK(m.p.isEgg());
  CHECK_EQ((int)m.p.evoCount, 0);
  CHECK(!m.p.evoBoost);
}
// el hueco es el hueco, aunque no se lea algo del que se fue: se puede sacar a otro
TEST(fuzz_save, sin_companero_y_sin_leer_lo_del_de_antes_se_saca_a_otro) {
  Mundo m = conDeTodo();
  hazlo(m, A_GUARDA, 0);
  CHECK(m.p.vacant);
  mockNvsFail("nick", 1000000);
  enciende(m);
  hazlo(m, A_SACA, 0);
  limpia();
  enciende(m);
  CHECK_EQ((int)m.p.speciesId, 1);
}
// tantas sin leer que no caben en la lista: no se escribe nada, y nadie sale de la granja
TEST(fuzz_save, sin_leer_muchas_a_la_vez_nadie_sale_de_la_granja) {
  Mundo m = conDeTodo();
  hazlo(m, A_GUARDA, 0);
  const Granja sd = m.sd;
  const MockNvs n = mockNvsCopy();
  enciende(m);
  for (const char *k : CLAVES)  // todas menos las del compañero
    if (!delCompa(k)) {
      mockNvsFail(k, 1000000);
      uint8_t raw[1024];
      m.p.prefs.getBytes(k, raw, sizeof(raw));
    }
  CHECK_EQ((int)m.p.prefs.nMal, 16);
  limpia();
  hazlo(m, A_SACA, 0);
  hazlo(m, A_ABRE, 0);
  m.p.save();
  CHECK_EQ(m.sd.size(), sd.size());
  CHECK(mockNvsCopy() == n);
}
// sin leer algo del compañero no se guarda a medias en la granja, ni nace otro encima
TEST(fuzz_save, un_companero_a_medio_leer_no_se_mueve) {
  for (const char *k : { "dexn", "vac", "born", "shy", "tatk", "medal", "nick" }) {
    Mundo m = conDeTodo();
    const MockNvs n = mockNvsCopy();
    mockNvsFail(k, 1000000);
    enciende(m);
    hazlo(m, A_GUARDA, 0);
    hazlo(m, A_SACA, 0);
    hazlo(m, A_ABRE, 0);
    for (int i = 0; i < 9; i++) hazlo(m, A_TOCA, 0);
    limpia();
    CHECK_EQ(m.sd.size(), gRicaSd.size());
    enciende(m);
    CHECK_EQ((int)m.p.speciesId, 4);
    CHECK(valor(mockNvsCopy(), k) == valor(n, k));
  }
}
TEST(fuzz_save, un_corte_no_gasta_el_objeto_sin_su_efecto) {
  conCortes(conDeTodo(), A_POCION, 0);
  conCortes(conDeTodo(), A_FRUTA, 0);
  conCortes(conDeTodo(), A_MENTA, 0);
  conCortes(conDeTodo(), A_CARAMELO, 0);
  conCortes(conDeTodo(6), A_MEGA, 0);
}
TEST(fuzz_save, un_corte_no_cobra_sin_dar_lo_comprado) {
  conCortes(conDeTodo(), A_COMPLEMENTO, 0);
  conCortes(conDeTodo(), A_PLANTA, 0);
  conCortes(conDeTodo(), A_SALE, 0);
}
TEST(fuzz_save, un_corte_al_elegir_el_inicial_o_al_despedirse) {
  limpia();
  mockNvsReset();
  Mundo m;
  randomSeed(5);
  enciende(m);
  conCortes(m, A_INICIAL, 2);
  conCortes(conDeTodo(), A_DESPIDE, 0);
  conCortes(conDeTodo(), A_GUARDA, 0);
}
TEST(fuzz_save, un_corte_al_cambiar_de_companero_no_mezcla_dos) {
  conCortes(conDeTodo(), A_SACA, 0);
  Mundo m = conDeTodo();  // y con un huevo del nido
  m.p.nest[0].ready = 1;
  m.p.save();
  conCortes(m, A_ABRE, 0);
}
TEST(fuzz_save, sin_sitio_no_se_paga_ni_se_cobra_sin_recibir) {
  for (int i = 0; i < SHOP_COUNT; i++) sinEscribir(A_COMPRA, i);
  sinEscribir(A_DIA, 0);
  sinEscribir(A_HIERBA, 0);
  sinEscribir(A_PIEDRA, 0);
  sinEscribir(A_PLANTA, 0);
  sinEscribir(A_CASA, 9, "+pts");
}
TEST(fuzz_save, lo_del_dia_no_se_cobra_otra_vez_al_reiniciar) {
  Mundo m = conDeTodo();
  m.hora += 86400;
  auto cobra = [&] {
    m.p.setClock(m.hora);
    m.p.openDay(true);
    for (int a : { A_HIERBA, A_HIERBA, A_HIERBA, A_PIEDRA, A_COSECHA }) hazlo(m, a, 0);
  };
  const uint16_t huevos = m.p.bag[eggItem(EGG_COMMON)];
  cobra();
  CHECK(m.p.bag[eggItem(EGG_COMMON)] > huevos);
  const Mundo una = guardado(m.sd, m.hora);
  for (int i = 0; i < 3; i++) {
    enciende(m);
    cobra();
    CHECK_EQ(m.p.points, una.p.points);
    CHECK(!memcmp(m.p.bag, una.p.bag, sizeof(m.p.bag)));
  }
}
TEST(fuzz_save, si_no_se_guarda_el_nido_no_se_gasta_el_huevo) {
  Mundo m = conDeTodo();
  m.p.nest[0] = NestEgg();  // que haya sitio
  m.p.save();
  const uint16_t antes = m.p.bag[eggItem(EGG_COMMON)];
  mockNvsFail("+nest", 1000000);
  CHECK_EQ((int)m.p.layEgg(EGG_COMMON), (int)NEST_BUSY);
  CHECK_EQ(m.p.bag[eggItem(EGG_COMMON)], antes);
  CHECK_EQ(enNido(m.p), 0);
  limpia();
  CHECK_EQ((int)m.p.layEgg(EGG_COMMON), (int)NEST_OK);
  enciende(m);
  CHECK_EQ(enNido(m.p), 1);
}
// el huevo de una region completa, sin granja: directo a la pantalla. Con un corte, o sigue el premio o esta el huevo
TEST(fuzz_save, un_corte_con_el_huevo_de_region) {
  Mundo ini = conDeTodo();
  ini.sd.clear();
  memset(ini.p.farmReg, 0, sizeof(ini.p.farmReg));
  ini.p.vacant = true, ini.p.speciesId = -1;
  ini.p.regionDone |= 1, ini.p.regionEggs |= 1;
  ini.p.save();
  const MockNvs n = mockNvsCopy();
  int cortes = 0;
  for (bool corta = true; corta; cortes++) {
    corta = false;
    mockNvsPaste(n);
    Mundo m = ini;
    mockNvsCutAt(cortes + 1);
    try { CHECK(m.p.hatchRegionEgg()); } catch (MockCut &) { corta = true; }
    mockNvsCutAt(0);
    const Mundo c = guardado(m.sd, m.hora);
    CHECK((c.p.regionEggs & 1) || (hayHuevo(c.p) && c.p.eggTarget >= 1 && DEX_TBL[c.p.eggTarget].rarity == R_LEGENDARIO));
  }
  CHECK(cortes > 1);
}
