// Dos en casa: el compañero y el de la granja que anda por el patio (yard.ino). Aqui se ve lo amigos que son:
// el saludo, donde se pone cada uno y las escenas. Las cuentas del cariño son de rel.h y las escenas, de duo.h;
// esto solo elige cuando, las pinta y guarda /rel.bin. En todo el fichero, 0 es el compañero y 1 el de la granja.

#include <SD_MMC.h>

#define REL_BIN "/rel.bin"
#define REL_BAK "/rel.bak"
#define REL_TMP "/rel.tmp"
#define REL_EVERY_MS 300000UL   // lo mas seguido que se escribe en la SD mientras se juega
#define DU_PEACE_MAX_MS 55000   // si a estas alturas de la riña no estan haciendo las paces, hechas quedan
#define DU_HELLO_MS 1600        // lo que dura un saludo
#define DU_FX_MS 1600           // y el efecto de un tipo

enum : uint8_t { DU_FREE, DU_WALK, DU_PLAY };  // a su aire; yendo a su sitio; en escena
enum : uint8_t { DM_HELLO = 0x40, DM_TYPE, DM_LEAF, DM_WARM, DM_GHOST };  // ratitos: entre escena y escena (du.scene)

static RelTable rel;
static RelPet *relFarm = nullptr;  // la granja, para relTrio (PSRAM)
static const char *relFrom = "-";  // de donde salio la tabla al arrancar (consola REL)

static struct {
  uint8_t mode = DU_FREE, scene = DS_NONE, step = 0;
  bool test = false, counted = false;  // consola DUO: ni puntos ni diario; ya ha contado
  bool petA = true;                    // el que empieza es el compañero
  uint32_t t0 = 0, last = 0;
  DuoCast cast;
  DuoFrame f;             // lo que se ve: a[0] el compañero, a[1] el de la granja
  bool on[2] = {}, flip[2] = {}, gone = false;  // si lo lleva esto; en espejo; el fantasma no esta
  DuoBody body[2];
  YardBody room[2][2];    // y el sitio que ocupan en el patio: de pie o andando, y dormidos
  YardBody guest;         // el del invitado
  float from[2][2], to[2][2];  // ratitos: de donde sale y adonde va cada uno
  uint32_t walk = 0;           // y cuanto tarda
  // la pareja
  RelPet me;              // el compañero; si cambia, es otro
  int16_t who = 0;        // el de la granja para el que vale lo que sigue
  RelPet he;
  uint8_t level = 0;
  int8_t match = 0;
  bool met = false, sulk = false;      // ya se conocen; estan enfadados
  bool side = false, hello = false;    // este paseo, juntos; por saludarse
  float oldX = 0, oldY = 0;
  // cuando
  uint32_t next = 0, mini = 0, together = 0, rain = 0;
  bool seen = false, slept = true;  // la principal estaba a la vista; antes, la pantalla estuvo a oscuras
  uint32_t ate = 0;
  // la riña
  uint8_t touched = 0;    // a quien ha tocado el niño (bits)
  bool helped = false;
  bool jealous = false;   // los celos y las paces que les siguen: no hay riña apuntada (duStart)
  uint8_t peace = DS_SORRY;  // con cual haran las paces: se decide al empezar la riña. Sin riña, la de siempre
  int16_t tapX = DUO_CX, tapY = 400;
  int16_t owedA = 0, owedB = 0;  // hicieron las paces sin que nadie lo viera: se ve cuando vuelvan a estar juntos. NVS "duowed"
  // los de hoy
  int16_t trio[3] = {};
  uint16_t day = 0xFFFF, home = 0xFFFF;
  int16_t trioFor = -1;
  uint32_t trioUs = 0;
  struct { int16_t dex = 0; uint8_t n[DS_COUNT] = {}; } today[4];  // las veces de cada escena, con cada uno
  DuoLog log;
  uint16_t apart = 0;     // los dias que llevaban sin verse al llegar
  DuoPets pets;           // las caricias seguidas
  DuoOnce once;           // las de una vez al dia que ya han salido hoy. NVS "duoonce", 8 bytes
  uint32_t garden = 0;    // dia del ultimo paso * 4 + el paso que toca; 0: aun no hay bancal. NVS "duogard"
  uint32_t man = 0;       // y el muñeco de nieve de hoy: dia * 4 + lo que hay hecho. NVS "duoman"
  bool egg = false;       // la escena del huevo, alrededor del de verdad: cuanto se corre
  int16_t eggX = 0, eggY = 0;
  uint32_t saved = 0;     // cuando se escribio la SD
  bool save = false;      // en cuanto se pueda
  uint32_t fx = 0;        // el efecto de un tipo: cuando empezo (0: nada)...
  uint8_t fxType = 0;
  int16_t fxX = 0, fxY = 0, fxH = 0;  // ...y donde
} du;

// ---------- quien es quien ----------

static int farmIdx(int16_t dex) {
  for (int i = 0; i < farmCount(); i++)
    if (farmAt(i).speciesId == dex) return i;
  return -1;
}
static RelPet relMine() {
  RelPet p;
  p.dex = pet.isEgg() || pet.vacant ? 0 : pet.speciesId;
  p.born = pet.bornEpoch;
  return p;
}
static RelPet relOf(int i) {  // el de la granja de ese indice
  RelPet p;
  if (i < 0) return p;
  const FarmEntry &e = farmAt(i);
  p.dex = e.speciesId;
  p.born = e.bornEpoch;
  p.home = e.farmEpoch;
  return p;
}
static uint16_t duToday() { return relDay(pet.lastSeenEpoch); }
static uint8_t duSky() { return gWxView.valid ? gWxView.kind : (uint8_t)WX_UNKNOWN; }
static int duMinute() { return pet.lastSeenEpoch ? (int)(pet.lastSeenEpoch / 60 % 1440) : 720; }
static const PmdMon &duPmd(int i) { return i ? farmPmd : pmd; }
static uint8_t duTemper(int i) { return personaOf(i ? yf.dex : pet.speciesId).temper; }

static DuoBody duMeasure(const PmdMon &m) {
  const PmdAct &q = m.acts[PMD_IDLE], &w = m.acts[PMD_WALKR], &z = m.acts[PMD_SLEEP];
  if (!q.frames) return DuoBody();
  uint16_t acts = 0;
  for (int i = 0; i < PMD_NACTS; i++) acts |= m.has(i) << i;
  DuoBody b = duoBody(q.data, q.w, q.h, w.frames ? w.data : nullptr, w.w, w.h, yardScale(m), acts, z.frames ? z.data : nullptr, z.w, z.h);
  if (m.has(PMD_ATTACK)) b.atk = pmdActTotalMs(m.acts[PMD_ATTACK]);
  return b;
}
static bool duStorm() { return duSky() == WX_STORM; }

static DuoBody duRoom(const PmdMon &m, YardBody &b, YardBody &z) {  // de pie o andando, y dormido
  static const uint8_t ACTS[] = { PMD_IDLE, PMD_WALKR, PMD_SLEEP };
  const DuoBody cuerpo = duMeasure(m);
  b = { cuerpo.w, 999, 0, 999999 };
  for (uint8_t k : ACTS) {
    const PmdAct &a = m.acts[k];
    z = b;
    if (!a.frames) continue;
    int x0 = a.w, x1 = 0, y0 = a.h, y1 = 0;
    for (int p = 0; p < a.w * a.h; p++)
      if (a.data[p] != 0xFF) { x0 = min(x0, p % a.w); x1 = max(x1, p % a.w + 1); y0 = min(y0, p / a.w); y1 = p / a.w + 1; }
    const int s = yardScale(m), pie = a.base ? a.base : a.h;
    b.w = max<int>(b.w, (x1 - x0) * s * 85 / 100);  // alguno da una cabezada de dia
    if (k == PMD_WALKR) b.w = max<int>(b.w, max(a.w - 2 * x0, 2 * x1 - a.w) * s * 80 / 100);  // con la cola
    z = { (int16_t)(cuerpo.w + 2 * cuerpo.nap[1]), (int16_t)((pie - y1) * s), (int16_t)((pie - y0) * s), (x1 - x0) * (y1 - y0) * s * s };  // por la derecha: duPose
    if (k == PMD_SLEEP) continue;
    b.low = min(b.low, z.low);
    b.top = max(b.top, z.top);
    b.area = min(b.area, z.area);
  }
  return cuerpo;
}
static void duMeasure() {
  for (int i = 0; i < 2; i++) du.body[i] = duRoom(duPmd(i), du.room[i][0], du.room[i][1]);
}
void duosGuest() {  // ha llegado un invitado
  YardBody z;
  du.guest = YardBody();
  if (guestPmd.acts[PMD_IDLE].frames) duRoom(guestPmd, du.guest, z);
}
float duosApartGuest(float y) { return yardApart(guestReportOn() ? YardBody() : du.guest, visitorGround(0), du.room[1][pet.sleeping], y, 0.12f); }

// lo que hay que separarlos de lado para que no se tapen, con el compañero pisando en py y el otro en y. Los
// inseparables duermen arrimados, y con tormenta el de la granja se pone delante
float duosApart(float py, float y, float mas = 0) {
  return yardApart(du.room[0][pet.sleeping], py, du.room[1][pet.sleeping], y, mas + (du.level != RL_CLOSE ? 0.12f : pet.sleeping ? 0.2f : duStorm() ? 0.23f : 0.12f));
}
static int duTouch() {  // a esta distancia se tocan
  return max((du.body[0].w + du.body[1].w) / 2 - 6, (int)ceilf(yardApart(du.room[0][0], 0, du.room[1][0], 0, 0.12f)));
}

// lo que hay entre los dos, para no buscarlo en cada fotograma
static void duPair() {
  du.level = relLevel(relPoints(rel, du.me, du.he));
  du.match = relFit(du.me, du.he);
  const RelRec *r = relFind(rel, du.me, du.he);
  du.met = r;
  du.sulk = r && r->flags & RF_PENDING;
}

// ---------- el fichero ----------

// entero, o -1 si esta pero no se ha podido leer; 0: no esta
static int relRead(const char *path, uint8_t *&b) {
  b = nullptr;
  if (!SD_MMC.exists(path)) return 0;
  File f = SD_MMC.open(path, FILE_READ);
  int n = f ? (int)f.size() : -1;
  if (n > 0 && (n > 1 << 20 || !(b = (uint8_t *)ps_malloc(n)) || (int)f.read(b, n) != n)) n = -1;
  if (f) f.close();
  return n;
}

static void relOpen() {
  uint8_t *b[3];
  int n[3];
  static const char *const PATH[3] = { REL_BIN, REL_BAK, REL_TMP };
  bool ok = true;
  for (int i = 0; i < 3; i++) ok &= (n[i] = relRead(PATH[i], b[i])) >= 0;
  if (!ok) {  // algo hay y no se lee: ni se usa ni se pisa
    rel.locked = true;
    relFrom = "no se lee";
  } else {
    RelFile r = relLoad(rel, b[0], n[0], b[1], n[1], b[2], n[2]);
    static const char *const NAME[] = { "nueva", REL_BIN, REL_TMP, REL_BAK };
    relFrom = rel.locked ? "de un firmware mas nuevo" : NAME[r];
    if (!rel.locked && (r == RELF_TMP || r == RELF_BAK)) {
      if (SD_MMC.exists(REL_BIN)) SD_MMC.remove(REL_BIN);
      if (r == RELF_TMP) SD_MMC.rename(REL_TMP, REL_BIN);
    }
  }
  for (uint8_t *p : b) free(p);
}

static bool relWrite() {
  uint8_t *b = (uint8_t *)ps_malloc(REL_FILE_MAX);
  size_t n = b ? relSave(rel, b, REL_FILE_MAX) : 0;
  bool ok = false;
  if (n) {
    File f = SD_MMC.open(REL_TMP, FILE_WRITE);
    if (f) {
      ok = f.write(b, n) == n;
      f.close();
    }
    if (ok && SD_MMC.exists(REL_BIN)) {  // el de antes queda de repuesto
      SD_MMC.remove(REL_BAK);
      ok = SD_MMC.rename(REL_BIN, REL_BAK);
    }
    ok = ok && SD_MMC.rename(REL_TMP, REL_BIN);
  }
  free(b);
  return ok;
}

static void duSave(uint32_t now) {
  if (pet.frozen) return;  // NESTTEST: nada se guarda (tampoco en duOwe, duKeep y tripSave)
  if (!rel.dirty || rel.locked || !sdReady) { du.save = false; return; }
  if (du.mode != DU_FREE && !du.save) return;  // en mitad de una escena se notaria
  if (!du.save && now - du.saved < REL_EVERY_MS) return;
  du.save = false;
  du.saved = now;
  if (relWrite()) rel.dirty = false;
  else Serial.println("rel: no se ha podido guardar");
}

void duosBegin() {  // despues de farmLoad y de la hora
  rel.rec = (RelRec *)ps_malloc(REL_MAX * sizeof(RelRec));
  relFarm = (RelPet *)ps_malloc((DEX_COUNT + 1) * sizeof(RelPet));
  if (sdReady) relOpen();
  Preferences p;
  if (p.begin("tamapoke", true)) {
    du.garden = p.getUInt("duogard", 0);
    du.man = p.getUInt("duoman", 0);
    const uint64_t once = p.getULong64("duoonce", 0);
    memcpy(&du.once, &once, sizeof(du.once));
    const uint32_t v = p.getUInt("duowed", 0);
    du.owedA = v >> 16;
    du.owedB = v & 0xFFFF;
    p.end();
  }
  du.me = relMine();
  du.saved = millis() - REL_EVERY_MS;
  duTrio();
}

// ---------- los tres de hoy ----------

static bool duTrioOld() { return du.day != duToday() || du.trioFor != du.me.dex || du.home != farmHomeCount(); }

// tarda unas decimas con media vida jugada: solo con la pantalla tapada o sin nadie en el patio
static void duTrio() {
  int out[3], n = relFarm ? min(farmCount(), DEX_COUNT + 1) : 0;
  for (int i = 0; i < n; i++) relFarm[i] = relOf(i);
  if (du.day != duToday()) {
    for (auto &t : du.today) t = {};
    du.log = DuoLog();
  }
  uint32_t t = micros();
  n = relTrio(rel, duToday(), relFarm, n, du.me, guestAbroad, out);
  du.trioUs = micros() - t;
  for (int i = 0; i < 3; i++) du.trio[i] = i < n ? relFarm[out[i]].dex : 0;
  du.day = duToday();
  du.trioFor = du.me.dex;
  du.home = farmHomeCount();
}

static void duOwe(int16_t a, int16_t b) {  // 0, 0: ya se han visto. Se apunta ya: la pantalla se apaga y puede que tambien la placa
  if (a == du.owedA && b == du.owedB) return;
  du.owedA = a;
  du.owedB = b;
  if (pet.frozen) return;
  Preferences p;
  p.begin("tamapoke", false);
  p.putUInt("duowed", (uint32_t)a << 16 | b);
  p.end();
}

static bool duOwed(int16_t dex) {
  return du.owedA && ((du.owedA == du.me.dex && du.owedB == dex) || (du.owedB == du.me.dex && du.owedA == dex));
}

// el que sale ahora: su indice en la granja, o -1. antes: el que acaba de irse
int duosNext(int16_t antes) {
  int k[3], n = 0;
  for (int16_t d : du.trio) {
    int i = d ? farmIdx(d) : -1;
    if (i >= 0 && !guestAbroad(d) && d != pet.speciesId) k[n++] = i;
  }
  for (int j = 0; j < n; j++)  // primero, el que tiene unas paces pendientes
    if (duOwed(farmAt(k[j]).speciesId) || relPeaceDue(rel, du.me, relOf(k[j]), millis())) return k[j];
  if (!n) return -1;
  int j = relSeat(n, random(0x7FFFFFFF));
  if (n > 1 && farmAt(k[j]).speciesId == antes) j = (j + 1) % n;
  return k[j];
}

// ---------- la pareja de ahora ----------

static uint8_t *duTimes() {  // las veces que han hecho hoy cada cosa
  int libre = 0;
  for (int i = 0; i < 4; i++) {
    if (du.today[i].dex == yf.dex) return du.today[i].n;
    if (!du.today[i].dex) { libre = i; break; }
  }
  du.today[libre] = {};
  du.today[libre].dex = yf.dex;
  return du.today[libre].n;
}

static uint8_t duSulk() { return du.sulk ? rel.quarrelA ? DK_NOW : DK_BEFORE : duOwed(yf.dex) ? DK_BEFORE : DK_OK; }
// en este arranque, ya toca (relPeaceDue sin buscar la ficha en cada vuelta)
static bool duPeaceDue(uint32_t now) { return rel.quarrelA && now - rel.quarrelMs >= REL_PEACE_MS; }

// el muñeco de nieve que hay en el patio: el de hoy y mientras haya nieve
static uint32_t duManDay() { return (uint32_t)(tripMap() - TRAVEL_HOME) << 20 | duToday() * 4UL; }  // se queda donde lo hicieron
static uint8_t duMan() { return (du.man & ~3UL) == duManDay() && yardSeasonNow() == SEASON_WINTER ? du.man & 3 : 0; }

// la escena del huevo va alrededor del que esta listo, si los dos caben a sus lados
static bool duEggFits() {
  const EggSpot *e = eggSpots();
  for (int i = 0; i < NEST_MAX; i++) {
    if (!pet.eggReady(i) || !e[i].b) continue;
    const int a = max(max(du.body[0].w, du.body[1].w) / 2 + 18, EGG_OX), y = 2 * e[i].b - 4;
    if (!duFits(2 * e[i].x - a, y) || !duFits(2 * e[i].x + a, y)) continue;
    du.eggX = 2 * e[i].x - DUO_CX;
    du.eggY = 2 * e[i].b - 4 - DUO_GROUND;
    return true;
  }
  return false;
}
static uint32_t duFrom() { return du.egg ? 1800 : 0; }  // sin el paseo del principio: ya van andando hasta el

static DuoNow duNow(uint32_t now) {
  DuoNow n;
  n.level = du.level;
  n.match = du.match;
  n.temperA = duTemper(0);
  n.temperB = duTemper(1);
  n.typeA = typeOf(pet.speciesId);
  n.typeB = typeOf(yf.dex);
  n.wx = duSky();
  n.hour = sceneHour();
  n.phase = gPhase;
  n.season = tripSeasons() ? todaySeason() : (uint8_t)SEASON_SUMMER;  // donde no hay invierno no se arriman por frio
  n.roof = tripIndoor();
  n.snow = yardSeasonNow() == SEASON_WINTER;
  n.wet = du.rain && now - du.rain < 3600000UL;
  n.sulk = duSulk();
  n.met = du.met;
  n.helped = du.helped;
  n.quarrelOk = relCanQuarrel(rel, du.me, du.he, duToday(), duMinute());
  n.fed = eatStart && now - eatStart < 600000UL;
  memcpy(n.today, duTimes(), sizeof(n.today));
  n.egg = n.today[DS_EGG] < 2 && duEggFits();
  n.snowman = duMan();
  n.today[DS_GARDEN] = du.garden && du.garden / 4 == duToday();
  for (int s = 0; s < DS_COUNT; s++)
    if (duoOnceADay(s) && duoOnceDone(du.once, duToday(), du.me.dex, du.he.dex, s)) n.today[s] = DUO_DONE;
  n.holiday = gHoliday;
  n.apart = du.apart;
  const TravelPlace *sitio = travelPlace(tripMap());
  n.ground = duoGround(sitio ? sitio->ground : -1);
  n.pets = duoPets(du.pets, now);
  n.petsB = du.pets.who;
  n.peace = du.peace;
  n.log = du.log;
  return n;
}

static bool duMood(uint8_t scene) { return scene == DS_SULK || duoIsPeace(scene); }
// de la riña (o de los celos) a las paces, todo seguido: ni el mensajero ni una caricia lo cortan
static bool duChain() { return du.mode != DU_FREE && !du.test && (rel.quarrelA || du.jealous); }

// ---------- empezar, acabar y cortar ----------

static bool duEggs() {
  for (int i = 0; i < NEST_MAX; i++)
    if (pet.eggReady(i)) return true;
  return false;
}

static void duLook(int i, int dir) {  // de pie: de lado (-1, 1) o hacia el niño (0)
  DuoActor &o = du.f.a[i];
  o.act = dir && duPmd(i).has(dir > 0 ? PMD_WALKR : PMD_WALKL) ? dir > 0 ? PMD_WALKR : PMD_WALKL : PMD_IDLE;
  o.ms = o.act == PMD_IDLE ? millis() : 0;
  o.face = dir;
}

static void duPlace(int i) {  // donde esta el actor, esta el bicho
  const DuoActor &o = du.f.a[i];
  if (i) { yf.x = yf.gx = o.x; yf.y = yf.gy = o.y; }
  else { beh.x = beh.targetX = o.x; beh.y = beh.targetY = o.y; }
}

static void duAt(uint32_t t) {  // la escena en ese instante, con el compañero en a[0]
  duoAt(du.cast, du.scene, t, du.f);
  if (du.egg) {  // el huevo ya esta ahi: solo lo demas, a su lado
    int n = 0;
    for (int i = 0; i < du.f.n; i++)
      if (du.f.p[i].id != DP_EGG) du.f.p[n++] = du.f.p[i];
    du.f.n = n;
    for (DuoActor &o : du.f.a) { o.x += du.eggX; o.y += du.eggY; }
    for (int i = 0; i < n; i++) { du.f.p[i].x += du.eggX; du.f.p[i].y += du.eggY; }
  }
  if (!du.petA) std::swap(du.f.a[0], du.f.a[1]);
}

static void duWhere() {  // los dos, de pie donde estan ahora
  du.f.n = 0;
  du.f.a[0] = { (int16_t)beh.x, (int16_t)beh.y, PMD_IDLE, millis(), 0, 0, 0, 0, DP_NONE };
  du.f.a[1] = { (int16_t)yf.x, (int16_t)yf.y, PMD_IDLE, millis(), 0, 0, 0, 0, DP_NONE };
}

static void duTake() {  // a partir de aqui los lleva la escena
  behEnd(millis());
  beh.mode = 0;
  beh.activity = ACT_IDLE;
  emoteUntil = 0;
  bubbleUntil = 0;
  du.on[0] = du.on[1] = true;
  du.flip[0] = du.flip[1] = du.gone = du.hello = false;
  du.counted = du.jealous = false;  // los celos los pone duStart: un gesto suelto (duMini) no los hereda
  duMeasure();
  du.last = millis();
}

static void duStart(uint8_t scene, uint8_t step, bool test) {
  duTake();
  du.scene = scene;
  du.test = test;
  du.egg = scene == DS_EGG && duEggFits();
  const RelRec *r = relFind(rel, du.me, du.he);
  du.jealous = !test && (scene == DS_JEALOUS || (duMood(scene) && duSulk() == DK_OK));
  if (scene == DS_JEALOUS) { du.touched = 0; du.helped = false; }
  if (scene == DS_BABY) du.petA = false;  // el que se va
  else if (duMood(scene) && r) { if (!du.jealous) du.petA = relBegan(*r) == du.me.dex; }  // tras los celos, los mismos papeles
  else du.petA = duoLeads(duTemper(0), pet.speciesId, duTemper(1), yf.dex);
  DuoCast &c = du.cast;
  c.step = step;
  c.trait = false;
  {  // que paso toca y a quien le va cada papel (solo en las que lo miran: duoSet)
    DuoNow n = duNow(millis());
    if (!du.petA) { std::swap(n.temperA, n.temperB); std::swap(n.typeA, n.typeB); n.petsB = !n.petsB; }
    if (duoSet(n, scene, c)) du.petA = !du.petA;
    if (test && step) c.step = step;
  }
  du.step = step = c.step;
  c.a = du.body[!du.petA];
  c.b = du.body[du.petA];
  c.level = du.level;
  c.match = du.match;
  c.late = duoLate(duTemper(du.petA), du.level);
  c.mirror = du.petA ? beh.x > yf.x : yf.x > beh.x;
  c.tapX = du.tapX & ~1;
  c.tapY = du.tapY & ~1;
  duAt(duFrom());
  for (int i = 0; i < 2; i++) { du.to[i][0] = du.f.a[i].x; du.to[i][1] = du.f.a[i].y; }
  duWhere();
  du.mode = DU_WALK;
  du.t0 = millis();
  Serial.printf("duo: escena %u.%u con #%d, nivel %u%s\n", scene, step, yf.dex, du.level, test ? " (prueba)" : "");
}

static void duFree(uint32_t now) {  // cada uno sigue con lo suyo desde donde esta
  du.mode = DU_FREE;
  du.on[0] = du.on[1] = du.flip[0] = du.flip[1] = du.gone = du.egg = false;
  du.f.n = 0;
  beh.mode = 0;
  beh.activity = ACT_IDLE;
  beh.t0 = now;
  beh.until = now + 1500 + random(1500);
  yf.gx = yf.x;
  yf.gy = yf.y;
  yf.last = yf.still = now;
  yf.wander = now + 3000;
}

static void duAgain(uint32_t now) {  // la siguiente, dentro de un rato; y en medio, un ratito
  du.next = now + (du.level == RL_CLOSE ? 30000 + random(15000) : 35000 + random(25000));
  du.mini = now + 12000 + random(8000);
}

static void duKeep(const char *key, uint32_t &v, uint32_t n) {  // el bancal, una vez al dia; el muñeco, lo que tarde en estar
  if (n == v) return;
  v = n;
  if (pet.frozen) return;
  Preferences p;
  p.begin("tamapoke", false);
  p.putUInt(key, v);
  p.end();
}

static void duOnceSave() {
  if (pet.frozen) return;
  uint64_t v;
  memcpy(&v, &du.once, sizeof(v));
  Preferences p;
  p.begin("tamapoke", false);
  p.putULong64("duoonce", v);
  p.end();
}

static void duCount() {  // ya han hecho lo bastante para que valga
  du.counted = true;
  if (du.test || du.scene >= DS_COUNT) return;
  uint8_t &n = duTimes()[du.scene];
  if (n < DUO_DONE - 1) n++;
  const uint16_t hoy = duToday();
  if (duoOnceADay(du.scene)) {
    duoOnceMark(du.once, hoy, du.me.dex, du.he.dex, du.scene);
    duOnceSave();
  }
  if (duoReunion(du.scene)) du.apart = 0;
  if (duoIsPeace(du.scene)) {
    if (!du.jealous) relPeace(rel, du.me, du.he, hoy, du.scene == DS_SOOTHE);
    else if (du.scene == DS_SOOTHE) relScene(rel, du.me, du.he, hoy);  // ha acariciado a los dos
    if (duOwed(yf.dex)) duOwe(0, 0);
    du.helped = false;
    du.peace = DS_SORRY;
  } else if (duoAfter(du.scene, du.level, false) == DS_NONE) {
    relScene(rel, du.me, du.he, hoy);
  }
  duPair();
}

// se acabo, o se corta: los dos se quedan donde estan
static void duEnd(uint32_t now, bool entera) {
  const uint8_t scene = du.scene;
  const bool jugada = du.mode == DU_PLAY;
  const uint32_t t = now - du.t0;
  if (jugada && scene < DS_COUNT && !du.counted && duoDone(scene, du.step, now - du.t0)) duCount();
  duFree(now);
  if (scene >= DS_COUNT) return;
  if (jugada && scene == DS_GARDEN && du.counted && !du.test) duKeep("duogard", du.garden, duToday() * 4UL + duoGardenNext(du.step, duoMs(DS_GARDEN, du.step)));
  if (jugada && scene == DS_SNOWMAN && !du.test) duKeep("duoman", du.man, duManDay() + duoSnowmanNext(du.step, t));
  duAgain(now);
  if (scene == DS_BABY) {  // se vuelve a la granja, sin prisa
    yf.phase = YR_LEAVE;
    yf.plan = 0;
    yf.side = yf.x < YARD_CX ? -1 : 1;
    yf.slow = true;
  } else if (entera && !du.test) {
    uint8_t s = duoAfter(scene, du.level, du.helped, du.peace);
    if (s != DS_NONE) duStart(s, 0, false);
  }
}

// las paces sin verlas: se apago la pantalla, se cambio de pagina o de compañero. La proxima vez que esten juntos
// se ve la de la flor
static void duSettle() {
  if (!rel.quarrelA) return;
  relPeace(rel, du.me, du.he, duToday(), false);
  rel.quarrelA = rel.quarrelB = 0;
  duOwe(du.me.dex, du.he.dex);
  du.helped = du.sulk = false;
  du.touched = 0;
}

// ---------- se puede? ----------

static bool duCan() {  // para seguir
  return yardOn() && yf.dex && yf.phase == YR_STAY && guestMainDrawn() && mainScreenFree() && !pet.questAway() && !guestCompanionAbroad() &&
         !guestReportOn() && !guestFarewellOn() && !mailVisitorOn() && !pet.evolving() && pet.mood() == MOOD_HAPPY && !bathUntil && !dragOn &&
         !timeLeft(dizzyUntil);
}

static bool duAble() {  // y para empezar: con luz, comido y de dia
  return duCan() && !dimStage && pet.fullness >= 40 && !Pet::isNightMinute(duMinute()) &&
         !bannerOn() && !pet.dayDue(!clockUnsure);  // ni un cartel encima, ni la tarjeta de la mañana por salir
}
static bool duReady() { return duAble() && !timeLeft(reactUntil) && !timeLeft(yf.nameUntil); }  // y sin nada a medias
static bool duCanStart() { return duReady() && !tripSeeing(); }  // ni algo que ver en el viaje

bool duosOn() { return du.mode != DU_FREE; }  // los dos los lleva esto (yard.ino, guest_scene.ino)
bool duosMeeting() { return yf.dex && ((du.mode != DU_FREE && du.scene == DS_BABY) || yf.slow); }
// que espere el mensajero: estan con el bebe o haciendo las paces. Si era otra cosa, se deja
bool duosHold() {
  if (du.mode == DU_FREE) return yf.dex && duOwed(yf.dex) && duReady();  // primero hacen las paces
  if (du.scene == DS_BABY || du.scene == DS_OVERNIGHT || duChain()) return true;
  duEnd(millis(), false);
  return false;
}
// el invitado se aparta: van a necesitar el centro
bool duosSoon() { return duReady() && (du.slept || duOwed(yf.dex) || (int32_t)(du.next - millis()) < 9000); }  // les toca enseguida
bool duosWant() { return du.mode != DU_FREE || (duCanStart() && (int32_t)(millis() - du.next) >= 0); }

// ---------- los ratitos: saludos y lo que hace cada tipo ----------

static int duHop(int dt, int n) {  // n saltitos de 400 ms
  if (dt < 0 || dt >= n * 400) return 0;
  return dt % 400 * (400 - dt % 400) / 2500;
}

static void duPut(uint8_t id, uint8_t frame, int x, int y, bool flip, bool front) {
  if (du.f.n < DUO_MAX_PROPS) du.f.p[du.f.n++] = { id, frame, (int16_t)(x & ~1), (int16_t)(y & ~1), flip, front };
}
static void duOver(int i, uint8_t id, uint8_t frame) { duPut(id, frame, du.f.a[i].x, du.f.a[i].y - du.f.a[i].lift - du.body[i].h - 4, false, true); }

// como saluda cada caracter, dt ms despues de empezar. Ya estan en su sitio; quien saluda es i
static void duHello(int i, int dt) {
  DuoActor &o = du.f.a[i];
  const DuoActor &tu = du.f.a[!i];
  const int in = tu.x > o.x ? 1 : -1, lejos = abs(tu.x - o.x), acerca = constrain(lejos - duTouch(), 0, 56);
  if (dt < 0) return;
  if (dt >= DU_HELLO_MS) {  // al acabar, donde estaba; el valiente y el travieso, donde han ido a parar
    if (duTemper(i) != TP_BRAVE && duTemper(i) != TP_NAUGHTY) return;
    dt = DU_HELLO_MS - 1;
  }
  auto nod = [&](int t) { if (dt >= t && dt < t + 350) { o.sink = 5; o.lean = in * 4; } };
  duLook(i, in);
  switch (duTemper(i)) {
    case TP_LIVELY: o.lift = duHop(dt, 3); break;  // tres saltos seguidos
    case TP_CALM: nod(500); break;                 // una cabezada
    case TP_EARNEST: nod(250); nod(900); break;    // dos, muy formal
    case TP_SHY:  // se encoge de espaldas y luego asoma
      if (dt < 800) { duLook(i, -in); o.sink = 5; }
      else { o.sink = 2; o.lean = in * 2; }
      break;
    case TP_BRAVE:  // un paso al frente y saca pecho
      o.x += in * min(dt / 20, min(20, acerca));
      if (dt > 450) { o.lean = -in * 2; duOver(i, DP_SPARK, dt / 400 & 1); }
      break;
    case TP_FOODIE:  // lo huele de arriba abajo
      o.lean = in * 3;
      o.sink = dt / 400 & 1 ? 5 : 0;
      if (dt > 900) duOver(i, DP_BERRY, 0);
      break;
    case TP_LAZY:  // sentado, y con una cabezada basta
      if (duPmd(i).has(PMD_SIT)) { duLook(i, 0); o.act = PMD_SIT; }
      o.sink = dt > 600 && dt < 1100 ? 5 : 2;
      break;
    case TP_CURIOUS:  // se arrima a verlo y vuelve
      o.x += in * (int)(acerca * (1 - cosf(2 * PI * dt / DU_HELLO_MS)) / 2);
      o.ms = dt;
      if (dt > 300) duOver(i, DP_ASK, 0);
      break;
    case TP_PROUD:  // primero posa para ti; luego ya lo mira
      if (dt < 1000) {
        duLook(i, 0);
        if (duPmd(i).has(PMD_POSE)) { o.act = PMD_POSE; o.ms = dt; }
        duOver(i, DP_SPARK, dt / 400 & 1);
      }
      break;
    case TP_GENTLE: {  // se acerca, lo toca un momento y vuelve
      int u = dt < 600 ? dt : dt < 1000 ? 600 : DU_HELLO_MS - dt;
      o.x += in * acerca * u / 600;
      if (dt >= 600 && dt < 1000) o.lean = in * 2;
      if (dt >= 600) duPut(DP_HEART, 2, (o.x + tu.x) / 2, o.y - max(du.body[0].h, du.body[1].h) - 4, false, true);
      break;
    }
    case TP_NAUGHTY:  // se le planta delante de una carrera y da dos saltos
      o.x += in * (acerca * min(dt, 600) / 600);
      if (dt < 600) o.ms = dt;
      else { o.lift = duHop(dt - 600, 2); if (dt < 1200) duOver(!i, DP_TICKS, 0); }
      break;
    case TP_DREAMY:  // en las nubes; tarda en verlo
      if (dt < 1000) { duLook(i, 0); duOver(i, DP_HUM, dt / 400 & 1); }
      else { duOver(i, DP_TICKS, 0); o.lift = duHop(dt - 1000, 1); }
      break;
  }
}

static void duFx(int i, uint32_t now) {  // el efecto de su tipo, donde esta
  du.fx = now ? now : 1;
  du.fxType = typeOf(i ? yf.dex : pet.speciesId);
  du.fxX = du.f.a[i].x;
  du.fxY = du.f.a[i].y;
  du.fxH = du.body[i].h;
}

// quien va adonde: lo cerca que se queda de cada uno y lo que tarda
static void duGo(int i, float x, float y, int vel) {
  yardClamp(x, y);
  eggsStand(x, y);
  if (!eggClear(eggSpots(), NEST_MAX, du.from[i][0], du.from[i][1], x, y)) return;  // un huevo en medio: desde donde esta
  du.to[i][0] = x;
  du.to[i][1] = y;
  du.walk = max(du.walk, (uint32_t)constrain(hypotf(x - du.from[i][0], y - du.from[i][1]) * 1000 / vel, 1.0f, 1800.0f));
}

static int duGap() {  // a que distancia hablan, segun lo amigos que sean
  static const uint8_t GAP[RL_COUNT] = { 90, 44, 14, 0 };
  return duTouch() + GAP[du.level & 3];
}

static bool duCabe(float x, float y, float fuera) {  // cabe ahi, no hay un huevo, y el invitado no esta delante
  float cx = x, cy = y;
  yardClamp(cx, cy);
  for (int i = 0; i < NEST_MAX; i++)
    if (eggSpots()[i].b && eggAway(eggSpots()[i], x, y) < 0.95f) return false;
  return fabsf(cx - x) + fabsf(cy - y) < fuera && yfGuest(x, y) >= 1.1f;
}
static bool duFits(float x, float y) { return duCabe(x, y, 6); }

static float duBeside(int s, float d, float y) {  // a ese lado del compañero; si ahi se acaba el patio y quedaria encima, al otro
  float x = beh.x + s * d, cy = y;
  yardClamp(x, cy);
  return beh.x + (fabsf(x - beh.x) < duTouch() - 4 && duFits(beh.x - s * d, y) ? -s : s) * d;
}

static bool duHidden(float x, float y, float px, float py) { return fabsf(x - px) < duosApart(py, y); }

// el fantasma sale por el otro lado; false: ahi no cabe
static bool duGhost(int who, float &x, float &y) {
  const float tx = du.from[!who][0], ty = du.from[!who][1];
  x = tx + (tx > du.from[who][0] ? 1 : -1) * (duTouch() + 10);
  y = ty;
  yardClamp(x, y);
  eggsStand(x, y);
  return who ? !duHidden(x, y, tx, ty) : !duHidden(tx, ty, x, y);
}

static void duMini(uint8_t kind, int who) {
  duTake();
  duWhere();
  du.scene = kind;
  du.test = false;
  du.petA = who == 0;
  du.walk = 1;
  for (int i = 0; i < 2; i++)
    for (int k = 0; k < 2; k++) du.from[i][k] = du.to[i][k] = i ? (k ? yf.y : yf.x) : (k ? beh.y : beh.x);
  const int s = yf.x < beh.x ? -1 : 1, gap = duGap(), d = fabsf(yf.x - beh.x);
  if (kind == DM_HELLO) {
    const float medio = (yf.y + beh.y) / 2;
    if (du.level == RL_STRANGER) duGo(1, duBeside(s, max(d / 2, gap), medio), medio, 35);  // a medio camino se para
    else if (du.level == RL_KNOWN && who == 0 && duFits(yf.x - s * gap, yf.y)) duGo(0, yf.x - s * gap, yf.y, 40);  // va uno y el otro espera
    else if (du.level == RL_KNOWN) duGo(1, duBeside(s, gap, beh.y), beh.y, 40);
    else if (du.level == RL_FRIEND) {  // los dos a la vez
      float y = (beh.y + yf.y) / 2, m = constrain((beh.x + yf.x) / 2, YARD_CX - 95.0f + gap / 2, YARD_CX + 95.0f - gap / 2);
      y = constrain(y, YARD_CY - 22.0f, YARD_CY + 22.0f);
      duGo(0, m - s * gap / 2, y, 45);
      duGo(1, m + s * gap / 2, y, 45);
    } else duGo(1, duBeside(s, gap, beh.y), beh.y, 100);  // viene corriendo (y da tres saltos: duMiniAt)
  } else if (kind == DM_LEAF || kind == DM_WARM) {  // el otro se arrima al del agua o al del fuego
    const int otro = !who, lado = otro ? s : -s, a = duTouch() + (du.level ? 0 : 12);
    float x = (who ? yf.x : beh.x) + lado * a, y = who ? yf.y : beh.y;
    if (!duFits(x, y)) x = (who ? yf.x : beh.x) - lado * a;
    duGo(otro, x, y, 60);
    if (fabsf(du.to[0][0] - du.to[1][0]) > a + 40) { du.scene = DM_TYPE; du.walk = 1; }  // no puede arrimarse
  }
  for (int k = 1; k <= 10; k++) {  // si por el camino se taparian, desde donde estan
    float p[4];
    for (int i = 0; i < 4; i++) p[i] = du.from[i / 2][i % 2] + (du.to[i / 2][i % 2] - du.from[i / 2][i % 2]) * k / 10;
    if (!duHidden(p[2], p[3], p[0], p[1])) continue;
    memcpy(du.to, du.from, sizeof(du.to));
    du.walk = 1;
    if (kind != DM_HELLO) du.scene = DM_TYPE;
    break;
  }
  float x, y;
  if (kind == DM_GHOST && !duGhost(who, x, y)) du.scene = DM_TYPE;
  du.mode = DU_PLAY;
  du.t0 = millis();
}

// un ratito en el instante t; false: se acabo
static bool duMiniAt(uint32_t t, uint32_t now) {
  const int who = !du.petA;
  duWhere();
  for (int i = 0; i < 2; i++) {
    DuoActor &o = du.f.a[i];
    const float u = min(t, du.walk) / (float)du.walk, dx = du.to[i][0] - du.from[i][0];
    o.x = du.from[i][0] + dx * u;
    o.y = du.from[i][1] + (du.to[i][1] - du.from[i][1]) * u;
    if (t < du.walk && fabsf(dx) > 3) { duLook(i, dx > 0 ? 1 : -1); o.ms = t; }
    else duLook(i, du.to[!i][0] > du.to[i][0] ? 1 : -1);
  }
  if (t < du.walk) return true;
  int dt = t - du.walk;
  if (du.scene == DM_HELLO) {
    if (du.level == RL_CLOSE) {  // de lo contento que esta, tres saltos
      if (dt < 1200) { du.f.a[1].lift = duHop(dt, 3); return true; }
      dt -= 1200;
    }
    const int otro = dt - 700 - duoLate(duTemper(!who), du.level);
    duHello(who, dt - 150);
    if (otro < 0) {}  // aun no se ha enterado
    else duHello(!who, otro);
    if (du.level >= RL_FRIEND && otro > 900) duPut(DP_HEART, 1, (du.f.a[0].x + du.f.a[1].x) / 2, du.f.a[0].y - max(du.body[0].h, du.body[1].h) - 10, false, true);
    return otro < DU_HELLO_MS + 200;
  }
  if (du.scene == DM_TYPE) {  // lo suyo: un saltito y el efecto; el otro, si se conocen, mira
    if (!du.counted) { duFx(who, now); du.counted = true; }
    du.f.a[who].lift = duHop(dt, 1);
    if (typeOf(who ? yf.dex : pet.speciesId) == TY_ROCK && dt > 400 && dt < 700) du.f.a[!who].lift = 2;  // retumba
    if (!du.level) duLook(!who, 0);
    return dt < DU_FX_MS;
  }
  if (du.scene == DM_LEAF) {  // de agua y llueve: le sujeta una hoja al otro
    du.f.a[who].lean = du.f.a[!who].x > du.f.a[who].x ? 2 : -2;
    if (dt > 4200) du.f.a[!who].lift = duHop(dt - 4200, 2);
    if (dt > 3000) duPut(DP_HUM, dt / 400 & 1, du.f.a[!who].x, du.f.a[!who].y - du.body[!who].h - 34, false, true);
    return dt < 6000;
  }
  if (du.scene == DM_WARM) {  // de fuego y hace frio: el otro se arrima a calentarse
    if (duPmd(who).has(PMD_SIT)) { duLook(who, 0); du.f.a[who].act = PMD_SIT; }
    du.f.a[!who].sink = dt / 700 & 1 ? 1 : 3;
    du.f.a[!who].lean = du.f.a[who].x > du.f.a[!who].x ? 2 : -2;
    if (dt > 3000) duPut(DP_HEART, dt / 500 & 1, (du.f.a[0].x + du.f.a[1].x) / 2, du.f.a[0].y - max(du.body[0].h, du.body[1].h) - 8, false, true);
    return dt < 6000;
  }
  // DM_GHOST: de noche desaparece y sale por el otro lado
  DuoActor &o = du.f.a[who], &tu = du.f.a[!who];
  const int antes = o.x, in = tu.x > o.x ? 1 : -1;
  float x, y;
  duGhost(who, x, y);
  du.gone = dt >= 600 && dt < 950;
  if (dt >= 600 && dt < 1000) duPut(DP_POOF, min((dt - 600) / 130, 2), antes, o.y, false, true);
  if (dt >= 800) { o.x = x; o.y = y; duLook(who, x < tu.x ? 1 : -1); }
  if (dt >= 800 && dt < 1200) duPut(DP_POOF, min((dt - 800) / 130, 2), (int)x, (int)y, false, true);
  if (dt >= 1200) o.lift = duHop(dt - 1200, 1);
  if (dt < 1500) duLook(!who, -in);                                     // lo busca donde estaba
  if (dt >= 1000 && dt < 1500) duOver(!who, DP_ASK, 0);
  if (dt >= 1500) { duLook(!who, x < tu.x ? -1 : 1); tu.lift = duHop(dt - 1500, 1); if (dt < 2100) duOver(!who, DP_TICKS, 0); }
  return dt < 3000;
}

static bool duCold() { return yardSeasonNow() == SEASON_WINTER || duSky() == WX_SNOW || pet.feelsCold(); }

static void duBreak() {  // entre escena y escena, lo que les sale por ser del tipo que son
  const uint8_t t[2] = { typeOf(pet.speciesId), typeOf(yf.dex) };
  const uint8_t quiere = duSky() == WX_RAIN ? TY_WATER : duCold() ? TY_FIRE : sceneHour() >= 20 || sceneHour() < 6 ? TY_GHOST : TY_COUNT;
  for (int i = 0; i < 2; i++)
    if (t[i] == quiere) {
      duMini(quiere == TY_WATER ? DM_LEAF : quiere == TY_FIRE ? DM_WARM : DM_GHOST, i);
      return;
    }
  duMini(DM_TYPE, random(2));
}

// ---------- a su aire: donde se pone el de la granja ----------

// adonde va, segun lo amigos que sean. false: a su aire (yfPick)
// la cama de los amigos: al lado del que ya duerme, lo mas cerca y en su fila que haya sitio; si no, con un huevo en medio
static bool duBed(float &gx, float &gy) {
  const int s = yf.x < beh.x ? -1 : 1;
  float mejor = 1e9f;
  for (int fila = -20; fila <= 20; fila += 5)
    for (int mas = 0; mas <= 60; mas += 10)
      for (int lado = 0; lado < 2; lado++) {
        const float mal = abs(fila) + mas + 5 * lado, y = beh.y + fila;  // si puede, sin cruzar
        if (mal >= mejor) continue;
        const float x = beh.x + (lado ? -s : s) * (max(duosApart(0, 0), duosApart(beh.y, y)) + 1 + mas);
        if (!duCabe(x, y, y > 298 ? 6 : 20) || !eggsStandOk(x, y)) continue;  // mas abajo estan las flores
        mejor = mal;
        gx = x;
        gy = y;
      }
  return mejor < 1e9f;
}

bool duosGoal(uint32_t now, float &gx, float &gy, float &vel) {
  if (pet.questAway() || pet.vacant || !du.me.dex) return false;
  const bool duerme = pet.sleeping, anda = beh.mode == 1 && !duerme, come = eatStart && now - eatStart < 5000;
  const float px = anda ? beh.targetX : beh.x, py = anda ? beh.targetY : beh.y;
  if (anda && (beh.targetX != du.oldX || beh.targetY != du.oldY)) {  // otro paseo: los amigos, la mitad de las veces, juntos
    du.oldX = beh.targetX;
    du.oldY = beh.targetY;
    du.side = random(2);
  }
  int gap = duGap(), bajo = 0;
  if (du.level == RL_STRANGER) {  // cada uno por su lado; si el otro se acerca, se va
    static const int16_t LEJOS[][2] = { { 84, 0 }, { 372, 0 }, { 128, 296 }, { 320, 296 } };  // 0: junto a lo del fondo
    if (!duerme && !duStorm() && hypotf(gx - px, gy - py) >= 130) return false;
    float mejor = -1;
    for (auto &l : LEJOS) {
      const float y = l[1] ? l[1] : visitorGround(0), d = hypotf(l[0] - px, y - py);
      float g;
      if (guestSpot(g) && yardGap(l[0], y, g, visitorGround(0)) < 1) continue;
      if (d > mejor && yfMeet(l[0], y, yfHurry(), 1) < 1) { mejor = d; gx = l[0]; gy = y; }
    }
    return true;
  }
  if (duerme && du.level >= RL_FRIEND && duBed(gx, gy)) return true;
  if (duerme) gap = du.level == RL_KNOWN ? gap : (int)duosApart(0, 0) + 1;
  else if (duStorm()) {
    gap = duTouch() + (du.level == RL_KNOWN ? 18 : 0);  // dos pasos mas cerca; pegado; delante, tapandolo
    if (du.level == RL_CLOSE) { bajo = 14; gap = max(26, (int)duosApart(0, bajo) + 1); }
    if (du.level >= RL_FRIEND) vel = 70;
  } else if (come) vel = 70;
  else if (du.level == RL_KNOWN && (anda || (int32_t)(now - yf.wander) < 0) && fabsf(yf.x - beh.x) > duTouch() + 20) return true;  // no lo sigue: ya ira
  else if (du.level == RL_FRIEND && anda && !du.side) return true;
  else if (du.level == RL_FRIEND && anda) vel = 45;
  else if (du.level == RL_CLOSE) {  // detras de el, un poco despues
    if (anda && hypotf(yf.x - beh.x, yf.y - beh.y) < gap + 18) return true;
    if (anda) { vel = 60; gx = beh.x - (beh.targetX > beh.x ? gap : -gap); gy = beh.y; yardClamp(gx, gy); return true; }
    vel = 60;
  }
  if (du.level == RL_KNOWN && !duerme && (int32_t)(now - yf.wander) >= 0) yf.wander = now + 7000 + random(8000);
  int s = yf.x < px ? -1 : 1;
  if (!duFits(px + s * gap, py) && duFits(px - s * gap, py)) s = -s;
  gx = px + s * gap;
  gy = py + bajo;
  yardClamp(gx, gy);
  return true;
}

// la postura de los dos cuando nadie los lleva: dormir, los truenos, la comida y mirarse
static void duPose(uint32_t now) {
  du.on[0] = du.on[1] = du.flip[0] = du.flip[1] = false;
  du.f.n = 0;
  if (!yf.dex || yf.phase != YR_STAY || pet.questAway() || pet.ceremony || !du.me.dex) return;
  const bool quieto = yf.act != PMD_WALKL && yf.act != PMD_WALKR;
  if (!quieto) return;
  duWhere();
  const int in = beh.x > yf.x ? 1 : -1, d = fabsf(beh.x - yf.x);
  const bool libre = beh.mode == 0 && (beh.activity == ACT_IDLE || beh.activity == ACT_LOOK || beh.activity == ACT_SIT) && pet.mood() == MOOD_HAPPY && !timeLeft(reactUntil);
  const int alto = (int)min(beh.y, yf.y) - max(du.body[0].h, du.body[1].h);
  DuoActor &el = du.f.a[1];
  if (pet.sleeping) {
    if (du.level < RL_FRIEND || d > max((float)duTouch(), max(duosApart(0, 0), duosApart(beh.y, yf.y))) + 65 || abs(du.f.a[0].y - du.f.a[1].y) > 21) return;  // aun viene
    du.on[1] = true;
    el.act = PMD_SLEEP;
    du.flip[yf.x > beh.x] = true;  // uno para cada lado
    if (du.flip[0]) { du.on[0] = true; du.f.a[0].act = PMD_SLEEP; }
    if (du.level == RL_CLOSE) el.lean = in * 3;  // y encima, la manta (duosFront)
    return;
  }
  if (duStorm()) {  // con cada relampago se encogen; el inseparable, no: esta delante
    const bool susto = now / 150 % 46 < 8;
    du.on[1] = true;
    duLook(1, du.level == RL_STRANGER ? -in : du.level == RL_CLOSE ? 0 : in);
    if (du.level != RL_CLOSE) el.sink = susto ? 5 : 1;
    if (susto && libre) {
      du.on[0] = true;
      duLook(0, du.level ? -in : 0);
      du.f.a[0].sink = 5;
    }
    return;
  }
  const int come = eatStart && now - eatStart < 5200 ? now - eatStart : -1, boca = yf.y - du.body[1].h * 2 / 5;
  if (come >= 0 && pet.mood() != MOOD_SAD) {
    const int cerca = duGap() + 12;
    if (du.level == RL_STRANGER) {  // lo ve y se da la vuelta
      du.on[1] = true;
      duLook(1, come < 700 ? in : -in);
    } else if (d > cerca) {
    } else if (du.level == RL_KNOWN) {  // espera a que acabe, y luego come el
      du.on[1] = true;
      duLook(1, in);
      if (come < EAT_ANIM_MS) { if (come > 600) duOver(1, DP_THINK, min((come - 600) / 300, 2)); }
      else { duPut(come < 4000 ? DP_BERRY : DP_HALF, 0, el.x + in * (du.body[1].hand - 4), boca, false, true); if (come > 3000 && farmPmd.has(PMD_EAT)) el.act = PMD_EAT, el.ms = now; }
    } else if (du.level == RL_FRIEND) {  // a medias y a la vez
      du.on[1] = true;
      duLook(1, in);
      if (come < EAT_ANIM_MS + 400) {
        if (farmPmd.has(PMD_EAT)) { el.act = PMD_EAT; el.ms = now; }
        duPut(DP_HALF, 0, el.x + in * (du.body[1].hand - 4), boca, in > 0, true);
      }
    } else {  // se la empuja al otro: primero tu
      du.on[1] = true;
      duLook(1, in);
      const int x0 = beh.x - in * du.body[0].hand, x1 = el.x + in * (du.body[1].hand - 4);
      if (come < 2000) {
        const float u = min(come, 700) / 700.0f;
        duPut(come < 1500 ? DP_BERRY : DP_HALF, 0, x0 + (x1 - x0) * u, boca, false, true);
        du.on[0] = true;
        duLook(0, -in);
        du.f.a[0].lean = come < 900 ? -in * 3 : 0;
        if (come > 800 && farmPmd.has(PMD_EAT)) { el.act = PMD_EAT; el.ms = now; }
      } else duPut(DP_HEART, come / 500 & 1, (beh.x + yf.x) / 2, alto - 8, false, true);
    }
    return;
  }
  // se miran: los desconocidos nunca; los demas, mas cuanto mas amigos
  static const uint16_t MIRA[RL_COUNT] = { 0, 1500, 2600, 3600 };
  const uint32_t c = now % 6000;
  if (c >= MIRA[du.level & 3] || ball.on || habitRoams()) return;
  du.on[1] = true;
  duLook(1, in);
  if (du.level >= RL_FRIEND && libre) {
    du.on[0] = c > 400;  // el otro, un poco despues
    duLook(0, -in);
  }
  if (du.level == RL_CLOSE && now / 6000 % 2 && d < duTouch() + 12)
    duPut(DP_HEART, c / 500 & 1, (beh.x + yf.x) / 2, alto - 8 - min((int)c / 200, 8), false, true);
}

// ---------- cada vuelta del bucle ----------

// otro compañero: la riña se arregla con el de antes y se guarda ya
static void duPartner() {
  if (du.mode != DU_FREE && du.scene != DS_BABY) duEnd(millis(), false);
  duSettle();
  du.me = relMine();
  du.who = 0;
  for (auto &t : du.today) t = {};
  du.pets = {};
  du.save = true;
}

static void duVisitor(uint32_t now) {  // ha llegado otro (o se ha ido)
  duSettle();
  du.who = yf.dex;
  du.together = 0;
  du.touched = 0;
  du.helped = false;
  du.peace = DS_SORRY;
  du.pets = {};
  if (!yf.dex) return;
  du.he = relOf(farmIdx(yf.dex));
  duMeasure();
  duPair();
  du.hello = du.met;
  du.mini = now;
  if (!du.met) du.next = now + 1500;
  du.apart = relApart(rel, du.me, du.he, duToday());  // antes de apuntar lo de hoy
  if (du.met) relMeet(rel, du.me, du.he, duToday());  // hoy tambien se han visto (la primera vez la apunta su escena)
}

// no entra andando: ya estaba en el patio
static void duInside(uint32_t now) {
  if (!yf.dex && !mailVisitorOn()) {
    yfNext = now;
    yfArrive(now);
  }
  if (!yf.dex || yf.phase != YR_IN) return;
  yf.phase = YR_STAY;
  yf.gx = 320;
  yf.gy = DUO_GROUND;
  yfPick(false);
  yf.x = yf.gx;
  yf.y = yf.gy;
  yf.wander = now + 7000;
  yf.change = now + 600000 + random(900000);
}

static void duOpened(uint32_t now) {  // se enciende la pantalla: el que haya, en su sitio, y a saludarse
  duInside(now);
  if (yf.dex != du.who) duVisitor(now);
  du.next = now + 4500 + random(1500);
  du.mini = now + 500;
  du.hello = du.met;
  if (!yf.dex) return;
  if (pet.sleeping) {  // a oscuras se han podido colocar los dos
    const int d = du.level == RL_STRANGER ? 70 : (du.level == RL_KNOWN ? duGap() : duTouch()) / 2;
    beh.x = beh.targetX = YARD_CX - d;
    beh.y = beh.targetY = DUO_GROUND;
    yf.x = YARD_CX + d;
  }
  if (beh.mode == 1) { beh.x = beh.targetX; beh.y = beh.targetY; }
  float vel;
  yf.wander = now;
  if (!duosGoal(now, yf.gx, yf.gy, vel)) return;
  if (duHidden(yf.gx, yf.gy, beh.x, beh.y)) yfPick(true);
  yf.x = yf.gx;
  yf.y = yf.gy;
}

void duosTick(uint32_t now) {
  static int16_t sitio = TRAVEL_HOME;
  if (tripMap() != sitio) { sitio = tripMap(); du.rain = 0; }  // donde llovia era en otro sitio
  if (duSky() == WX_RAIN || duStorm()) du.rain = now ? now : 1;
  const RelPet yo = relMine();
  if (yo.dex != du.me.dex || (yo.dex && yo.born != du.me.born)) duPartner();

  const bool drawn = guestMainDrawn(), seen = drawn && guestMainVisible();
  static bool wasOff = false;
  const bool off = !seen && (screenOff || standbyClock(powerCtx(now)));  // enchufada no se apaga: sale el reloj
  if (off && !wasOff) du.save = true;
  wasOff = off;
  if (!drawn) {
    if (du.mode != DU_FREE) duEnd(now, false);
    duSettle();
    if (yf.dex && !pet.ceremony && (yf.phase >= YR_LEAVE || (int32_t)(now - yf.change) >= 0 || du.day != duToday()) && (!yf.slow || du.slept)) yfEnd(now);  // nadie lo ve irse
  }
  if (!seen) du.slept |= dimStage || off;
  if (duTrioOld() && (!seen || !yf.dex)) duTrio();
  if (du.day != duToday() && yf.dex && du.mode == DU_FREE && !pet.sleeping) yardFarmLeave();  // las 7: que pasen los de hoy

  if (yf.dex != du.who) duVisitor(now);
  if (rel.quarrelA && now - rel.quarrelMs >= (du.mode == DU_PLAY && duMood(du.scene) && du.scene != DS_SULK ? 59000UL : DU_PEACE_MAX_MS)) duSettle();
  if (!yf.dex && du.mode != DU_FREE) { du.mode = DU_FREE; du.on[0] = du.on[1] = false; du.f.n = 0; }

  if (seen && !du.seen) {
    if (du.slept) duOpened(now);
    else du.next = max(du.next, now + 2500);
    du.slept = false;
  }
  du.seen = seen;
  duSave(now);
  if (!yf.dex) return;

  static uint32_t last = 0;  // cada 10 minutos juntos a la vista
  if (drawn && yf.phase == YR_STAY && du.met && !pet.questAway()) du.together += min(now - last, (uint32_t)1000);
  last = now;
  if (du.together >= 600000UL) {
    du.together = 0;
    relTogether(rel, du.me, du.he, duToday());
    duPair();
  }

  if (du.mode == DU_FREE) {
    duPose(now);
    if (!duCanStart()) return;
    const uint8_t sulk = duSulk();
    const bool due = (int32_t)(now - du.next) >= 0;
    if (!sulk && !due) {
      if ((int32_t)(now - du.mini) < 0 || duStorm() || !du.met || ball.on || duHidden(yf.x, yf.y, beh.x, beh.y)) return;
      if (du.hello) {
        du.next = max(du.next, now + 4000);
        duMini(DM_HELLO, duoLeads(duTemper(0), pet.speciesId, duTemper(1), yf.dex) ? 0 : 1);
      } else if (du.next - now > 8000) duBreak();
      du.mini = du.next + 60000;
      return;
    }
    if (!guestAside()) return;  // el invitado aun esta en medio
    uint8_t s = sulk == DK_NOW && !du.helped && !duPeaceDue(now) ? (uint8_t)DS_SULK : duoPick(duNow(now), random(0x7FFFFFFF));
    if (s == DS_NONE) { du.next = now + 15000; return; }
    duStart(s, s == DS_GARDEN ? du.garden & 3 : 0, false);
    return;
  }

  // en escena
  nextBubble = max(nextBubble, now + 4000);
  if (!duCan() && !(du.test && !pet.evolving() && pet.mood() != MOOD_SLEEPING && yardOn() && yf.phase == YR_STAY && mainScreenFree())) { duEnd(now, false); return; }
  if (timeLeft(reactUntil)) {  // lo han tocado
    if (duChain()) { du.touched |= 1; reactUntil = 0; }
    else if (du.scene != DS_BABY) { duEnd(now, false); return; }
  }
  if ((du.jealous ? du.touched >> du.petA & 1 : du.touched == 3) && duChain() && du.scene != DS_SOOTHE) du.helped = true;  // con celos, basta el celoso (B)
  if (du.helped && (rel.quarrelA || du.jealous) && du.scene != DS_SOOTHE) {  // el niño ayuda: a consolarse ya
    du.touched = 0;
    duFree(now);
    duStart(DS_SOOTHE, 0, false);
    return;
  }
  const float dt = gvDt(now, du.last);
  du.last = now;
  if (du.mode == DU_WALK) {
    bool ya = true;
    duWhere();
    for (int i = 0; i < 2; i++) {
      float &x = i ? yf.x : beh.x, &y = i ? yf.y : beh.y;
      float gx = du.to[i][0], gy = du.to[i][1];
      const float d = hypotf(gx - x, gy - y), paso = dt * (du.level == RL_CLOSE ? 60 : 42);
      if (d > paso) eggsWay(x, y, gx, gy);  // rodeando los huevos
      const float dx = gx - x, dy = gy - y, k = min(paso / max(hypotf(dx, dy), 0.1f), 1.0f);
      if (d > paso) {
        x += dx * k;
        y += dy * k;
        ya = false;
      } else { x = du.to[i][0]; y = du.to[i][1]; }
      DuoActor &o = du.f.a[i];
      o.x = x;
      o.y = y;
      duLook(i, d > paso ? (dx > 0 ? 1 : -1) : du.to[!i][0] > du.to[i][0] ? 1 : -1);
      if (d > paso && o.act != PMD_IDLE) o.ms = now;
      else if (d > paso) o.lift = duHop(now % 400, 1);  // sin dibujo de andar, a saltitos
    }
    beh.targetX = beh.x;
    beh.targetY = beh.y;
    if (!ya) {
      if ((int32_t)(now - du.t0) > 25000) duEnd(now, false);  // con signo: DUO (consola) empieza despues del now de esta vuelta
      return;
    }
    if (!du.test) {
      if (duoIsQuarrel(du.scene, du.level)) {
        if (!relQuarrel(rel, du.petA ? du.me : du.he, du.petA ? du.he : du.me, duToday(), duMinute(), now)) { duEnd(now, false); return; }
        du.peace = duoPeace(duoPeaceWay(du.scene, duTemper(0), duTemper(1), random(2)));
        du.touched = 0;
        du.helped = false;
        duPair();
      }
      if (du.scene != DS_SULK) duoPlayed(du.log, du.scene);
    }
    du.mode = DU_PLAY;
    du.t0 = now - duFrom();
  }
  uint32_t t = now - du.t0;
  if (du.scene >= DS_COUNT) {
    if (!duMiniAt(t, now)) { duFree(now); return; }
  } else {
    if (du.scene == DS_SULK && !du.test && rel.quarrelA) {  // enfadados hasta que tocan las paces: se repite la parte de en medio
      if (duPeaceDue(now)) { if (t < 6400) du.t0 = now - (t = 6400); }
      else if (t >= 6000) { du.t0 += 3800; t -= 3800; }
    }
    if (!du.counted && duoDone(du.scene, du.step, t)) duCount();
    if (t >= duoMs(du.scene, du.step)) { duAt(t); duPlace(0); duPlace(1); duEnd(now, true); return; }
    duAt(t);
  }
  duPlace(0);
  duPlace(1);
  yf.last = now;
}

// ---------- pintar ----------

// como lo lleva la escena (0 el compañero, 1 el de la granja); nullptr: a su aire
const DuoActor *duosActor(int i) {
  if (!du.on[i]) return nullptr;
  pmdWarp = { du.f.a[i].lean, du.f.a[i].sink, du.flip[i], du.gone && i == !du.petA };
  return &du.f.a[i];
}

static void duDraw(const DuoProp &p) {
  const DuoSprite &s = duoSprite(p.id, p.frame);
  const int x0 = p.x - s.w, y0 = p.y - 2 * s.h;
  for (int r = 0; r < s.h; r++)
    for (int c = 0, e; c < s.w; c = e) {
      const uint8_t v = s.px[r * s.w + (p.flip ? s.w - 1 - c : c)];
      for (e = c + 1; e < s.w && s.px[r * s.w + (p.flip ? s.w - 1 - e : e)] == v; e++) {}
      if (v != DUO_CLEAR) gfx->fillRect(x0 + 2 * c, y0 + 2 * r, 2 * (e - c), 2, C565(DUO_PAL[v][0], DUO_PAL[v][1], DUO_PAL[v][2]));
    }
}

// el efecto de cada tipo: por donde van, que forma tienen y de que dos colores
enum : uint8_t { FX_FEET, FX_UP, FX_DOWN, FX_OUT, FX_ROUND, FX_STAY };
enum : uint8_t { FSH_DOT, FSH_BIG, FSH_RING, FSH_CROSS, FSH_LEAF, FSH_STAR, FSH_BOLT, FSH_SHADE };
struct TypeFx { uint8_t move, shape; uint16_t c1, c2; };
static const TypeFx TYPE_FX[TY_COUNT] = {
  { FX_FEET, FSH_DOT, C565(0xf0, 0xe0, 0xb8), C565(0xd8, 0xc0, 0x90) },   // normal: polvo claro
  { FX_ROUND, FSH_DOT, C565(0xf8, 0x90, 0x30), C565(0xff, 0xd0, 0x50) },  // fuego: un aro calido
  { FX_UP, FSH_DOT, C565(0x48, 0x98, 0xe0), C565(0xa8, 0xd8, 0xf8) },     // agua: gotas
  { FX_STAY, FSH_LEAF, C565(0x50, 0xa0, 0x38), C565(0x98, 0xd0, 0x58) },  // planta: sale una mata donde pisa
  { FX_OUT, FSH_BOLT, C565(0xff, 0xd8, 0x30), C565(0xff, 0xf4, 0xb0) },   // electrico: chispas
  { FX_DOWN, FSH_CROSS, C565(0xff, 0xff, 0xff), C565(0x98, 0xd8, 0xf0) }, // hielo: copos
  { FX_OUT, FSH_STAR, C565(0xff, 0xc8, 0x40), C565(0xff, 0xff, 0xff) },   // lucha: estrellas
  { FX_UP, FSH_RING, C565(0x98, 0x58, 0xb8), C565(0xd0, 0x98, 0xe0) },    // veneno: pompas moradas
  { FX_FEET, FSH_DOT, C565(0x90, 0x60, 0x30), C565(0xb8, 0x88, 0x50) },   // tierra: terrones
  { FX_DOWN, FSH_LEAF, C565(0xf4, 0xf4, 0xff), C565(0xb0, 0xc0, 0xe0) },  // volador: plumas
  { FX_ROUND, FSH_RING, C565(0xf0, 0x70, 0xa8), C565(0xff, 0xc0, 0xe0) }, // psiquico: luces que giran
  { FX_OUT, FSH_LEAF, C565(0x88, 0xa8, 0x28), C565(0xc8, 0xd8, 0x60) },   // bicho: trocitos de hoja
  { FX_FEET, FSH_BIG, C565(0x98, 0x90, 0x80), C565(0xc0, 0xb8, 0xa0) },   // roca: lascas
  { FX_UP, FSH_BIG, C565(0x80, 0x70, 0xb0), C565(0xb8, 0xa8, 0xd8) },     // fantasma: jirones palidos
  { FX_FEET, FSH_DOT, C565(0x78, 0x60, 0xd0), C565(0xb0, 0xa0, 0xf0) },   // dragon: una polvareda morada
  { FX_STAY, FSH_SHADE, C565(0x38, 0x30, 0x40), C565(0x58, 0x48, 0x68) }, // siniestro: su sombra crece
  { FX_STAY, FSH_STAR, C565(0xff, 0xff, 0xff), C565(0xb0, 0xc8, 0xd8) },  // acero: un destello
  { FX_ROUND, FSH_STAR, C565(0xff, 0xa0, 0xc8), C565(0xff, 0xe8, 0x90) }, // hada: polvo de estrellas
};

static void duDrawFx(uint8_t type, int fx, int fy, int fh, float u) {  // u: de 0 a 1
  const TypeFx &t = TYPE_FX[type % TY_COUNT];
  if (t.shape == FSH_SHADE) {
    gfx->fillEllipse(fx, fy, 14 + 34 * sinf(u * PI), 5 + 6 * sinf(u * PI), t.c1);
    return;
  }
  const int n = t.move == FX_STAY ? (t.shape == FSH_STAR ? 1 : 3) : 6;
  for (int i = 0; i < n; i++) {
    const uint16_t c = i & 1 ? t.c2 : t.c1;
    const int lado = i & 1 ? 1 : -1;
    int x = fx, y = fy;
    switch (t.move) {
      case FX_FEET: x += lado * (14 + (i / 2) * 8 + 26 * u); y -= (6 + i * 3) * sinf(u * PI); break;
      case FX_UP: x += (i * 37 % 60) - 30; y -= 10 + (fh + 10) * fmodf(u + i / 6.0f, 1); break;
      case FX_DOWN: x += (i * 37 % 70) - 35 + 5 * sinf(u * 9 + i); y -= (fh + 24) * (1 - fmodf(u + i / 6.0f, 1)); break;
      case FX_OUT: x += (18 + 34 * u) * cosf(i * PI / 3); y -= fh / 2 + (14 + 28 * u) * sinf(i * PI / 3); break;
      case FX_ROUND: x += 38 * cosf(u * 2.5f + i * PI / 3); y -= fh / 3 - 14 * sinf(u * 2.5f + i * PI / 3); break;
      default: if (t.shape == FSH_STAR) { x += 16; y -= fh - 8; } else { x += (i - 1) * 12; y += 2; } break;
    }
    const bool mata = t.move == FX_STAY && t.shape == FSH_LEAF;
    const int r = t.move == FX_STAY ? (int)(16 * min(1.0f, min(u, 1 - u) * 4)) : u > 0.8f ? 3 : 6;
    switch (t.shape) {
      case FSH_DOT: gfx->fillCircle(x, y, r - 1, c); break;
      case FSH_BIG: gfx->fillTriangle(x - r, y + r - 1, x + r, y + r / 2, x - 1, y - r, c); break;
      case FSH_RING: for (int k = 0; k < 3; k++) gfx->drawCircle(x, y, r + k, c); break;
      case FSH_CROSS: gfx->fillRect(x - r, y - 1, 2 * r + 1, 3, c); gfx->fillRect(x - 1, y - r, 3, 2 * r + 1, c); break;
      case FSH_LEAF:
        if (mata) gfx->fillTriangle(x - 5, y, x + 5, y, x + (i - 1) * 9, y - r, c);
        else gfx->fillTriangle(x - r - 1, y - 2, x + r + 1, y - r, x, y + r, c);
        break;
      case FSH_STAR: gfx->fillTriangle(x - r - 2, y, x + r + 2, y - 2, x, y + 3, c); gfx->fillTriangle(x, y - r - 4, x - 2, y + r + 4, x + 3, y, c); break;
      case FSH_BOLT: gfx->fillTriangle(x - 4, y + 1, x + 5, y - 11, x + 2, y + 1, c); gfx->fillTriangle(x + 4, y - 3, x - 5, y + 9, x - 2, y - 3, c); break;
    }
  }
}

static void duLeaf() {  // la hoja que les tapa la lluvia, y su tallo hasta quien la sujeta
  const DuoActor &o = du.f.a[!du.petA];
  const int x = (du.f.a[0].x + du.f.a[1].x) / 2, y = min(du.f.a[0].y, du.f.a[1].y) - max(du.body[0].h, du.body[1].h) - 6;
  const int w = abs(du.f.a[0].x - du.f.a[1].x) / 2 + 34;
  const uint16_t borde = C565(0x26, 0x50, 0x28), hoja = C565(0x67, 0xa8, 0x42), luz = C565(0xa0, 0xcc, 0x4d);
  gfx->drawLine(x, y, o.x, o.y - du.body[!du.petA].h / 3, borde);
  gfx->drawLine(x + 1, y, o.x + 1, o.y - du.body[!du.petA].h / 3, borde);
  for (int r = 0; r < 12; r++) {  // filas de 2 pixeles, como todo lo del patio
    const int m = (int)(w * sqrtf(1 - (11 - r) * (11 - r) / 144.0f)) & ~1;
    gfx->fillRect(x - m, y - 22 + 2 * r, 2 * m, 2, borde);
    if (r && r < 11) gfx->fillRect(x - m + 2, y - 22 + 2 * r, 2 * m - 4, 2, r < 5 ? luz : hoja);
  }
  gfx->fillRect(x - w + 12, y - 2, 2 * w - 24, 2, hoja);
  for (int k = -2; k <= 2; k++) gfx->drawLine(x, y - 20, x + k * w / 3, y - 2, borde);
}

// los amigos se acuestan juntos, aunque para llegar haya que pasar por delante del que ya duerme
bool duosBed(float x, float y) {
  return pet.sleeping && du.level >= RL_FRIEND && fabsf(x - beh.x) > duosApart(beh.y, y) - 2;
}

static void duBlanket() {  // una manta para los dos
  const int x = ((int)beh.x + (int)yf.x) / 2 & ~1, y = ((int)max(beh.y, yf.y) & ~1) + 4;
  const int w = ((int)fabsf(beh.x - yf.x) / 2 + (du.body[0].w + du.body[1].w) / 5) & ~7;
  const uint16_t borde = C565(0x2b, 0x1d, 0x20), a = C565(0x3c, 0x8e, 0xc9), b = C565(0xf5, 0xef, 0xda);
  gfx->fillRoundRect(x - w - 2, y - 26, 2 * w + 4, 28, 5, borde);
  gfx->fillRoundRect(x - w, y - 24, 2 * w, 24, 4, a);
  for (int k = -w + 8; k < w - 4; k += 16) gfx->fillRect(x + k, y - 18, 6, 18, b);
  gfx->fillRect(x - w + 2, y - 24, 2 * w - 4, 6, b);  // el doblez
}

static void duWarm(uint32_t now) {  // el calor del de fuego: un aro que respira despacio
  const DuoActor &o = du.f.a[!du.petA];
  const float r = 44 + 6 * sinf(now / 500.0f);
  for (int i = 0; i < 12; i++) {
    const float a = i * PI / 6 + now / 2500.0f;
    gfx->fillCircle(o.x + r * cosf(a), o.y - 8 + r * 0.45f * sinf(a), 3, i & 1 ? C565(0xff, 0xd0, 0x50) : C565(0xf8, 0x90, 0x30));
  }
}

// lo que se queda en su sitio, desde yardFront: el bancal y el muñeco de nieve (mientras lo hacen, el de la escena)
void duosGround(int y0, int y1) {
  const bool play = du.mode == DU_PLAY;
  DuoProp p[3];
  int n = play && du.scene == DS_SNOWMAN ? 0 : duoSnowman(duMan(), p);
  if (du.garden && !(play && du.scene == DS_GARDEN)) n += duoGardenBed(du.garden & 3, du.garden / 4 != duToday(), p + n);
  for (int i = 0; i < du.f.n; i++)
    if (du.f.p[i].id == DP_SNOWMAN) p[n++] = du.f.p[i];
  for (int i = 0, base = 0; i < n; i++) {
    if (i < 1 || p[i].id == DP_BED || p[i - 1].id != DP_BED) base = p[i].y;  // la zanahoria, con su bancal
    if (base > y0 && base <= y1) duDraw(p[i]);
  }
}

// lo que va con los dos, desde yardFront: la primera llamada es por detras de ellos y la ultima, por delante
void duosFront(int y0, int y1) {
  const uint32_t now = millis();
  const int fondo = visitorGround(0);
  if (!yf.dex) return;
  for (int i = 0; i < du.f.n; i++)
    if (du.f.p[i].id != DP_SNOWMAN && (du.f.p[i].front ? y1 == LCD_HEIGHT : y0 == fondo)) duDraw(du.f.p[i]);
  const bool ratito = du.mode == DU_PLAY && du.scene >= DS_COUNT && now - du.t0 >= du.walk;
  if (y0 == fondo && ratito && du.scene == DM_WARM) duWarm(now);
  if (y1 != LCD_HEIGHT) return;
  if (ratito && du.scene == DM_LEAF) duLeaf();
  if (du.on[1] && pet.sleeping && du.level == RL_CLOSE && fabsf(beh.y - yf.y) <= 12 && fabsf(beh.x - yf.x) < max((float)duTouch(), duosApart(0, 0)) + 25) duBlanket();
  if (du.fx && now - du.fx >= DU_FX_MS) du.fx = 0;
  if (du.fx) duDrawFx(du.fxType, du.fxX, du.fxY, du.fxH, (now - du.fx) / (float)DU_FX_MS);
  for (int i = 0; i < 2; i++) {  // ataca sin tener el dibujo
    const DuoActor &o = du.f.a[i];
    if (du.on[i] && o.flash) duDrawFx(typeOf(i ? yf.dex : pet.speciesId), o.x, o.y, du.body[i].h, o.flash / 100.0f);
  }
}

// al tocar al de la granja: quien es, los corazones y como se llevan
void duosTag(const char *name, int cx, int top) {
  const char *nivel = T((StrId)(S_REL_STRANGER + (du.level & 3)));
  const int wn = textW(name, 2), wl = textW(nivel, 2) + 4 * 18 + 4, w = max(wn, wl) + 20, h = 58;
  const int x = constrain(cx - w / 2, 42, 424 - w), y = constrain(top - h - 12, 117, 240), tip = constrain(cx, x + 10, x + w - 10);
  gfx->fillTriangle(tip - 7, y + h - 1, tip + 7, y + h - 1, tip, y + h + 8, UI_INK);
  gfx->fillRoundRect(x, y, w, h, 9, UI_WHITE);
  gfx->drawRoundRect(x, y, w, h, 9, UI_INK);
  gfx->fillTriangle(tip - 5, y + h - 2, tip + 5, y + h - 2, tip, y + h + 5, UI_WHITE);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(x + (w - wn) / 2, y + 10);
  printT(name);
  const int x0 = x + (w - wl) / 2;
  for (int i = 0; i < 4; i++) heartShape(x0 + 8 + i * 18, y + 40, 7, i <= du.level ? C565(0xe8, 0x40, 0x68) : UI_TRACK);
  gfx->setTextColor(UI_INK);
  setCur(x0 + 4 * 18 + 4, y + 34);
  printT(nivel);
}

// ---------- lo que llega de fuera ----------

void duosPetted(int i) {  // una caricia: 0 al compañero, 1 al de la granja
  const uint32_t now = millis();
  duoPetted(du.pets, i, now);
  if (du.mode == DU_FREE && duAble() && !tripSeeing() && duoWeight(duNow(now), DS_JEALOUS)) du.next = duoPetsNext(du.pets, now, du.next);  // con lo que hace al tocarlo aun a medias, vale: duosTick espera
}

// un toque en la principal. true: era para ellos
bool duosTap(int16_t x, int16_t y) {
  if (du.mode == DU_FREE) return false;
  if (du.mode == DU_PLAY && duoSkips(du.scene)) {  // con prisa: ya se han conocido
    if (!du.counted) duCount();
    duEnd(millis(), false);
    sfxPlay(SFX_TAP);
    return true;
  }
  if (!duChain()) return false;
  du.tapX = x;
  du.tapY = y;
  for (int i = 0; i < du.f.n; i++) {  // la nube
    const DuoProp &p = du.f.p[i];
    if (p.id != DP_CLOUD || abs(x - p.x) > 34 || y < p.y - 46 || y > p.y + 14) continue;
    du.helped = true;
    sfxPlay(SFX_HEART);
    return true;
  }
  if (touchOnFarm) du.touched |= 2;
  else if (inPetZone(x, y)) du.touched |= 1;
  return false;
}

// nace un bebe: lo que hereda del que estaba. Antes de Pet::commitHatch; el cambio de compañero ya lo guarda
void duosBorn(const PetRec &old, const PetRec &baby) {
  if (old.speciesId < 1) return;
  RelPet a, b;
  a.dex = old.speciesId;
  a.born = old.bornEpoch;
  b.dex = baby.speciesId;
  b.born = baby.bornEpoch;
  int n = relFarm ? min(farmCount(), DEX_COUNT + 1) : 0;
  for (int i = 0; i < n; i++) relFarm[i] = relOf(i);
  relBaby(rel, a, b, relFarm, n, duToday());
  du.save = true;
}

// ha evolucionado: sus amigos, con el
void duosEvolved(int16_t old) {
  if (pet.speciesId == old) return;
  if (du.owedA == old || du.owedB == old) duOwe(pet.speciesId, du.owedA == old ? du.owedB : du.owedA);
  RelPet p = relMine();
  p.dex = old;
  relEvolve(rel, p, pet.speciesId);
  du.me = relMine();
  du.who = 0;
  du.save = true;
}

// el bebe que sale y el que estaba se conocen en el patio; luego, andando, a la granja. dex: el de los dos que se va.
// Con mas huevos listos solo se asoma: la entera, con el ultimo
void duosHandover(int16_t dex, bool shiny) {
  const uint32_t now = millis();
  if (pet.speciesId != du.me.dex || pet.bornEpoch != du.me.born) duPartner();
  ensureMon();
  if (du.mode != DU_FREE) duFree(now);
  if (yf.dex) yfEnd(now);
  if (mailVisitorOn()) mvLeave();  // esto va antes: lo que trae sin abrir sigue en la bandeja y vuelve al acabar (duosHold)
  if (!farmPmd.load(dex, shiny)) return;
  yf.dex = dex;
  yf.phase = YR_STAY;
  yf.last = now;
  yf.change = now + 600000;
  beh.x = YARD_CX + 40;  // el que se va, por la izquierda
  yf.x = YARD_CX - 40;
  duVisitor(now);
  duStart(DS_BABY, duEggs() ? 1 : 0, false);
  for (int i = 0; i < 2; i++) {  // acaba de quitarse la pantalla del huevo: ya en su sitio
    du.f.a[i].x = du.to[i][0];
    du.f.a[i].y = du.to[i][1];
    duPlace(i);
  }
}

// ---------- consola ----------

void consoleDuo(const String &s) {  // DUO <escena> [paso]: ya, sin contar para nada
  const int n = s.toInt(), sp = s.indexOf(' '), paso = sp > 0 ? s.substring(sp + 1).toInt() : 0;
  if (!s.length() || !isdigit(s[0]) || n >= DS_COUNT) { Serial.printf("DUO 0-%d [paso]\n", DS_COUNT - 1); return; }
  wakeUI();
  duInside(millis());
  if (!yf.dex || !yardOn() || !mainScreenFree() || pet.sleeping) { Serial.println("DUO: hace falta el patio a la vista, tu Pokemon despierto y alguien en la granja"); return; }
  const uint32_t now = millis();
  if (du.mode != DU_FREE) duEnd(now, false);
  yf.phase = YR_STAY;
  if (yf.dex != du.who) duVisitor(now);
  duStart(n, paso & 3, true);
}

void consoleRel() {  // REL: los tres de hoy y como va el de ahora
  Serial.printf("rel: dia %u, %u fichas (%s%s), %u escenas y %u rinas hoy, trio en %lu us\n", duToday(), rel.h.n, relFrom,
                rel.dirty ? ", sin guardar" : "", rel.h.scenes, rel.h.quarrels, (unsigned long)du.trioUs);
  static const char *const NAME[RL_COUNT] = { "desconocidos", "conocidos", "amigos", "inseparables" };
  for (int16_t d : du.trio) {
    int i = d ? farmIdx(d) : -1;
    if (i < 0) continue;
    const uint8_t pts = relPoints(rel, du.me, relOf(i));
    Serial.printf("  #%d %s: %s (%u)%s\n", d, dexName(d), NAME[relLevel(pts)], pts, d == yf.dex ? " <- en el patio" : "");
  }
  Serial.printf("  bancal: paso %u, dia %lu; muneco de nieve: %u\n", (unsigned)(du.garden & 3), (unsigned long)(du.garden / 4), duMan());
}
