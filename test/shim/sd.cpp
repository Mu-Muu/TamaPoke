#include "SD_MMC.h"
#include "Preferences.h"  // MockCut
#include "ff.h"
#include <map>
#include <set>
#include <vector>

#define STDIO_BUF 4096

// los datos van aparte del nombre: tras un renombrado a medias, dos nombres tienen los mismos
struct Data { std::string bytes; bool freed = false; };
struct Node { std::string path; std::shared_ptr<Data> d; std::string host; };
static std::map<std::string, Node> gFiles;  // por su nombre para la FAT (ver key)
static std::set<std::string> gDirs;
static std::set<MockFile *> gOpen;
static size_t gRoom = SIZE_MAX;
static int gOps = 0, gAt = 0, gTimes = 1, gMisuse = 0, gEmptied = 0;
static MockSdFault gFault = SDF_FAIL;
static bool gOff = false, gPuesta = true;
struct Malo { std::string k; size_t a, b; };
static std::vector<Malo> gMalos;

struct MockFile {
  std::string k, path;
  size_t pos = 0;
  bool out = false, dir = false;
  std::vector<std::string> list;  // lo que queda por recorrer de una carpeta
  MockFile() { gOpen.insert(this); }
  ~MockFile() { gOpen.erase(this); }
};

static std::string key(const std::string &p) {
  std::string out;
  for (char c : p + "/") {
    if (c == '/')
      while (!out.empty() && (out.back() == ' ' || out.back() == '.')) out.pop_back();
    out += c >= 'A' && c <= 'Z' ? c + 32 : c;
  }
  out.pop_back();
  return out;
}
static void traer(Node &n) {  // un fichero del ordenador, la primera vez que se abre
  if (n.host.empty()) return;
  if (FILE *f = fopen(n.host.c_str(), "rb")) {
    char b[65536];
    for (size_t k; (k = fread(b, 1, sizeof(b), f)) > 0;) n.d->bytes.append(b, k);
    fclose(f);
  }
  n.host.clear();
}
static std::string parent(const std::string &k) { return k.substr(0, k.rfind('/')); }
// la raiz existe siempre, como en la FAT
static bool hayDir(const std::string &k) { return k.empty() || gDirs.count(k); }
static bool busy(const std::string &k) {
  for (MockFile *f : gOpen)
    if (f->k == k) { gMisuse++; return true; }
  return false;
}
static void loseBuffer(MockFile *f) {
  if (!f->out || !gFiles.count(f->k)) return;
  std::string &b = gFiles[f->k].d->bytes;
  b.resize(b.size() > STDIO_BUF ? b.size() - STDIO_BUF : 0);
}
// borrar suelta los datos: el otro nombre que los tuviera ya no se puede leer
static bool drop(const std::string &k) {
  if (!gFiles.count(k)) return false;
  gFiles[k].d->freed = true;
  return gFiles.erase(k);
}
// un fichero nuevo cae en el hueco de unos datos sueltos, si algun nombre los sigue teniendo (lo peor que puede pasar)
static std::shared_ptr<Data> room() {
  for (auto &e : gFiles)
    if (e.second.d->freed) {
      *e.second.d = Data();
      return e.second.d;
    }
  return std::make_shared<Data>();
}
static void powerOff() {
  for (MockFile *f : gOpen) loseBuffer(f);
  gOff = true;
  throw MockCut();
}

// una operacion: whole la hace, part la deja a medias
template <class R, class F, class G> static R op(R bad, F whole, G part) {
  if (gOff) return bad;
  ++gOps;
  if (!gPuesta) return bad;
  if (gOps < gAt || gOps >= gAt + gTimes || !gAt) return whole();
  switch (gFault) {
    case SDF_CUT_BEFORE: part(); powerOff(); break;
    case SDF_CUT_AFTER:
    case SDF_CUT_SHARED: whole(); powerOff(); break;
    case SDF_FAIL: return part();
    default: whole();
  }
  return bad;
}
template <class R, class F> static R op(R bad, F whole) { return op(bad, whole, [&] { return bad; }); }

MockSd SD_MMC;

static uint32_t gSerie = 0x1234, gMountMs = 0;
static int gMountFails = 0;
static bool gSinSerie = false;
static MockSdMounts gMounts;
bool MockSd::begin(const char *, bool, bool) {
  gMounts.begins++;
  mockAdvanceMillis(gMountMs);
  if (gMountFails > 0) return gMountFails--, false;
  return gPuesta;
}
void MockSd::end() { gMounts.ends++; }
FRESULT f_getlabel(const char *, char *, DWORD *vsn) {
  gMounts.labels++;
  if (!gPuesta || gOff || gSinSerie) return FR_DISK_ERR;
  *vsn = gSerie;
  return FR_OK;
}
void mockSdCard(bool puesta, uint32_t serie) { gPuesta = puesta, gSerie = serie; }
void mockSdBad(const std::string &path, size_t a, size_t b) { gMalos.push_back({ key(path), a, b }); }
void mockSdNoSerial(bool no) { gSinSerie = no; }
void mockSdMountFails(int n) { gMountFails = n; }
void mockSdMountMs(uint32_t ms) { gMountMs = ms; }
MockSdMounts mockSdMounts() { return gMounts; }

bool MockSd::mkdir(const String &path) {
  std::string k = key(path);
  return op(false, [&] { return !gFiles.count(k) && (parent(k).empty() || gDirs.count(parent(k))) && gDirs.insert(k).second; });
}
bool MockSd::exists(const String &path) {
  std::string k = key(path);
  return op(false, [&] { return gFiles.count(k) || gDirs.count(k); });
}
bool MockSd::remove(const String &path) {
  std::string k = key(path);
  return op(false, [&] { return !busy(k) && drop(k); });
}
bool MockSd::rename(const String &from, const String &to) {
  std::string a = key(from), b = key(to);
  return op(false, [&] {
    if (busy(a) || !gFiles.count(a) || gFiles.count(b) || gDirs.count(b) || !hayDir(parent(b))) return false;
    gFiles[b] = Node{ to, gFiles[a].d, gFiles[a].host };
    if (gFault != SDF_CUT_SHARED || gOps != gAt) gFiles.erase(a);
    return true;
  });
}
File MockSd::open(const String &path, const char *mode) {
  std::string k = key(path);
  return op(File(), [&] {
    bool out = mode[0] != 'r', dir = gDirs.count(k);
    if (out ? dir || !hayDir(parent(k)) || busy(k) : !dir && !gFiles.count(k)) return File();
    if (out && (mode[0] == 'w' || !gFiles.count(k))) {
      gEmptied += gFiles.count(k);
      drop(k);
      gFiles[k] = Node{ path, room(), "" };
    }
    std::shared_ptr<MockFile> f = std::make_shared<MockFile>();
    f->k = k;
    f->path = path;
    f->out = out;
    f->dir = dir;
    if (!dir) traer(gFiles[k]);
    if (out) f->pos = gFiles[k].d->bytes.size();
    for (auto &e : gFiles)
      if (dir && parent(e.first) == k) f->list.push_back(e.second.path);
    return File(f);
  });
}

size_t File::write(const uint8_t *src, size_t n) {
  if (!p_ || !p_->out || gOff) return 0;
  auto put = [&](size_t want) {
    size_t used = 0;
    for (auto &e : gFiles) used += e.second.d->bytes.size();
    std::string &b = gFiles[p_->k].d->bytes;
    const size_t en = std::min(p_->pos, b.size()), encima = b.size() - en;  // tras un seek, encima de lo que habia
    size_t fit = encima + (gRoom > used ? gRoom - used : 0), k = want < fit ? want : fit;
    b.replace(en, k, (const char *)src, k);
    p_->pos = en + k;
    return k;
  };
  return op((size_t)0, [&] { return put(n); }, [&] { return put(n / 2); });
}
size_t File::read(uint8_t *dst, size_t n) {
  if (!p_ || p_->dir || p_->out || gOff) return 0;
  return op((size_t)0, [&] {
    if (gFiles[p_->k].d->freed) return (size_t)0;
    for (const Malo &m : gMalos)
      if (m.k == p_->k && p_->pos < m.b && p_->pos + n > m.a) return (size_t)0;
    const std::string &b = gFiles[p_->k].d->bytes;
    size_t left = p_->pos < b.size() ? b.size() - p_->pos : 0, k = left < n ? left : n;
    memcpy(dst, b.data() + p_->pos, k);
    p_->pos += k;
    return k;
  });
}
bool File::seek(uint32_t pos) {
  if (!p_ || gOff || pos > size()) return false;
  p_->pos = pos;
  return true;
}
size_t File::size() const { return p_ && !p_->dir && gFiles.count(p_->k) ? gFiles[p_->k].d->bytes.size() : 0; }
void File::close() {
  if (!p_) return;
  std::shared_ptr<MockFile> f = p_;
  p_.reset();
  op(0, [&] { f->out = false; return 0; }, [&] { loseBuffer(f.get()); f->out = false; return 0; });
}
bool File::isDirectory() const { return p_ && p_->dir; }
const char *File::name() const { return p_ ? p_->path.c_str() + p_->path.rfind('/') + 1 : ""; }
File File::openNextFile() {
  if (!p_ || p_->list.empty()) return File();
  std::string next = p_->list.front();
  p_->list.erase(p_->list.begin());
  return SD_MMC.open(next);
}

void mockSdReset() {
  gFiles.clear();
  gDirs = { "/mons" };
  gRoom = SIZE_MAX;
  gMisuse = gEmptied = 0;
  gOff = false;
  mockSdCard(true);
  gMountFails = gMountMs = 0;
  gSinSerie = false;
  gMalos.clear();
  gMounts = MockSdMounts();
  mockSdFaultAt(0, SDF_FAIL);
}
void mockSdPut(const std::string &path, const std::string &bytes) { gFiles[key(path)] = Node{ path, std::make_shared<Data>(Data{ bytes }), "" }; }
void mockSdHost(const std::string &path, const std::string &file) { gFiles[key(path)] = Node{ path, std::make_shared<Data>(), file }; }
bool mockSdHas(const std::string &path) { return gFiles.count(key(path)); }
std::string mockSdBytes(const std::string &path) {
  if (!mockSdHas(path)) return "";
  traer(gFiles[key(path)]);
  Data &d = *gFiles[key(path)].d;
  return d.freed ? "(roto)" : d.bytes;
}
int mockSdNames(const std::string &path) { return mockSdHas(path) ? (int)gFiles[key(path)].d.use_count() : 0; }
size_t mockSdCount() { return gFiles.size(); }
void mockSdRoom(size_t n) { gRoom = n; }
void mockSdFaultAt(int n, MockSdFault f, int times) { gAt = n; gFault = f; gTimes = times; gOps = 0; }
int mockSdOps() { return gOps; }
void mockSdPowerOn() { gOff = false; mockSdFaultAt(0, SDF_FAIL); }
int mockSdOpen() { return (int)gOpen.size(); }
int mockSdMisuse() { return gMisuse; }
int mockSdEmptied() { return gEmptied; }
MockSdCopy mockSdCopy() {
  MockSdCopy c;
  for (auto &e : gFiles) c.files[e.second.path] = { e.second.d->freed ? "" : e.second.d->bytes, e.second.host };
  c.dirs = gDirs;
  return c;
}
void mockSdPaste(const MockSdCopy &c) {
  mockSdReset();
  gDirs = c.dirs;
  for (auto &f : c.files) gFiles[key(f.first)] = Node{ f.first, std::make_shared<Data>(Data{ f.second.bytes }), f.second.host };
}
