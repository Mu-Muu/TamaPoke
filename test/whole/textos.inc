// Que cada texto quepa: dentro de su caja, dentro del cristal y sin pisar a otro. Se mira en cada fotograma de cada prueba,
// con lo que se ha pintado de verdad (shim/textspy.h), no con lo que el sketch cree que mide.
// Para verlos: TEXTO_DIR=carpeta deja una foto y una linea por cada caso, sin fallar; TEXTO_LANG=n juega en ese idioma;
// TEXTO_TODO=carpeta, una foto de cada pantalla con algun texto nuevo y al lado (.lst) los que tiene
#include <fcntl.h>
#include <map>
#include <unistd.h>

#define CRISTAL 234  // de radio: lo que cae mas lejos del centro no se ve

static std::string textoPagina() {
  static const struct { const bool *open; const char *n; } P[] = {
    { &shopOpen, "tienda" }, { &farmOpen, "granja" }, { &chOpen, "deportes" }, { &gymsOpen, "gimnasios" }, { &mapbookOpen, "mapas" },
    { &funOpen, "ocio" }, { &linkOpen, "vernos" }, { &friendsOpen, "amigos" }, { &hubOpen, "actividades" }, { &galleryOpen, "pokedex" },
    { &kbOpen, "apodo" }, { &clockOpen, "ajustes" }, { &cardOpen, "ficha" } };
  if (restActive()) return "descanso";
  if (restUiOpen()) return "padres";
  for (auto &p : P)
    if (*p.open) return p.n;
  return pet.awaitingStarter() ? "inicio" : "principal";
}
// por dentro del borde, y a los lados con dos pixeles de aire
static bool dentroDe(const Pintado &t, const Pintado &c) { return t.x0 > c.x0 + 2 && t.x1 < c.x1 - 2 && t.y0 > c.y0 + 1 && t.y1 < c.y1 - 1; }
static bool seTocan(const Pintado &a, const Pintado &b) { return a.x0 <= b.x1 && b.x0 <= a.x1 && a.y0 <= b.y1 && b.y0 <= a.y1; }
static std::string donde(const Pintado &p) {
  return "[" + std::to_string(p.x0) + "," + std::to_string(p.y0) + " a " + std::to_string(p.x1) + "," + std::to_string(p.y1) + "]";
}

static void textoMal(const char *que, const Pintado &t, const Pintado *otro) {
  static std::set<std::string> vistos;
  std::string s;
  for (char c : t.s)
    if (!isdigit((unsigned char)c)) s += c;  // con otro numero es el mismo caso
  const std::string clave = std::to_string(gLang) + "|" + textoPagina() + "|" + que + "|" + s;
  if (!vistos.insert(clave).second) return;
  const std::string linea = clave + "|" + t.s + "|" + donde(t) + (otro ? " con " + donde(*otro) + " " + otro->s : "") + " lejos " + std::to_string(t.lejos);
  if (const char *dir = getenv("TEXTO_DIR")) {
    const std::string f = std::string(dir) + "/" + std::to_string(std::hash<std::string>()(clave));
    const int fd = open((f + ".txt").c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644);
    if (fd < 0) return;
    if (write(fd, linea.data(), linea.size()) < 0) {}
    close(fd);
    foto((f + ".ppm").c_str());
    return;
  }
  testFail("texto", 0, linea);
}

static bool textoNuevo(const std::string &f) {  // el primero que lo ve, entre todos los procesos
  const int fd = open(f.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644);
  if (fd >= 0) close(fd);
  return fd >= 0;
}
static void textosApunta(const std::vector<Pintado> &w, const std::string &dir) {
  static std::set<std::string> vistos;
  bool nuevo = false;
  std::string todos, pag = textoPagina();
  for (auto &t : w) {
    if (t.que != Pintado::TEXTO) continue;
    std::string s = pag + "|";
    for (char c : t.s) s += isdigit((unsigned char)c) ? '0' : c;
    todos += t.s + "\n";
    if (vistos.insert(s).second && textoNuevo(dir + "/" + std::to_string(std::hash<std::string>()(s)) + ".t")) nuevo = true;
  }
  if (!nuevo) return;
  const std::string f = dir + "/" + pag + "_" + std::to_string(std::hash<std::string>()(todos));
  if (FILE *o = fopen((f + ".lst").c_str(), "w")) { fputs(todos.c_str(), o); fclose(o); }
  foto((f + ".ppm").c_str());
}

// lo que se ha llegado a pintar, para saber que cadenas de i18n.cpp no sale nunca (textosFaltan)
static std::set<std::string> gTextosVistos;
static void textosGuarda(const std::vector<Pintado> &w) {
  std::string antes;
  for (auto &t : w) {
    if (t.que != Pintado::TEXTO) continue;
    gTextosVistos.insert(t.s);
    if (!antes.empty()) gTextosVistos.insert(antes + " " + t.s);  // una frase partida en dos lineas
    antes = t.s;
  }
}
// ¿esta en `s` lo que sale de este formato? los trozos fijos, en orden (puede ir dentro de una linea mas larga)
static bool saleDe(const char *f, const std::string &s) {
  size_t en = 0;
  std::string trozo;
  for (;; f++) {
    if (*f && (*f != '%' || f[1] == '%')) { trozo += *f, f += *f == '%'; continue; }
    const size_t k = s.find(trozo, en);
    if (k == std::string::npos) return false;
    if (!*f) return true;
    en = k + trozo.size();
    trozo.clear();
    while (f[1] && !strchr("sudcf", *++f)) {}
  }
}
static std::string textosFaltan(const std::set<int> &sinUso) {
  std::string faltan;
  for (int i = 0; i < STR_COUNT; i++) {
    if (sinUso.count(i)) continue;
    bool sale = false;
    for (auto &v : gTextosVistos)
      if ((sale = v.find(T((StrId)i)) != std::string::npos || saleDe(T((StrId)i), v))) break;
    if (!sale) faltan += " " + std::to_string(i) + "=" + T((StrId)i);
  }
  return faltan;
}

static void textosMira() {
  if (const char *l = getenv("TEXTO_LANG"))
    if (gLang != atoi(l)) { consola(std::string("LANG ") + l); return; }
  std::vector<Pintado> w;  // lo que se repinta desplazado para engordarlo es un solo texto
  for (auto &p : gVolcado) {
    if (p.que == Pintado::TEXTO && !w.empty() && w.back().que == p.que && w.back().s == p.s && abs(w.back().x0 - p.x0) <= 8 && abs(w.back().y0 - p.y0) <= 8) {
      auto &a = w.back();
      a.x0 = min(a.x0, p.x0), a.x1 = max(a.x1, p.x1), a.y0 = min(a.y0, p.y0), a.y1 = max(a.y1, p.y1), a.lejos = max(a.lejos, p.lejos);
      continue;
    }
    w.push_back(p);
  }
  textosGuarda(w);
  if (const char *dir = getenv("TEXTO_TODO")) textosApunta(w, dir);
  for (size_t i = 0; i < w.size(); i++) {
    const Pintado &t = w[i];
    if (t.que != Pintado::TEXTO || t.s.find_first_not_of("zZ") == std::string::npos) continue;  // las zetas flotan
    if (t.lejos > CRISTAL) textoMal("cristal", t, nullptr);
    if (t.s.find("WWWW") == std::string::npos && t.s.size() > 2 && !t.s.compare(t.s.size() - 2, 2, "..") && t.s[t.s.size() - 3] != '.') textoMal("cortado", t, nullptr);  // fitText lo recorto; solo se deja con un nombre de 16 letras de las anchas
    if (shopOpen && !gCjkFont && t.y1 - t.y0 < 11 && std::count_if(t.s.begin(), t.s.end(), [](unsigned char c) { return isalpha(c) || c > 127; }) > 2) textoMal("chico", t, nullptr);  // en la tienda, ninguno: fitText los estrecha antes
    if (getenv("TEXTO_CHICO") && t.y1 - t.y0 < 11 && t.s.size() > 2) textoMal("chico", t, nullptr);  // para mirarlos: a tamaño 1 cuesta leer
    const int cx = (t.x0 + t.x1) / 2, cy = (t.y0 + t.y1) / 2;
    for (size_t k = i; k-- > 0;) {  // de lo ultimo que se pinto debajo a lo primero
      const Pintado &c = w[k];
      if (!seTocan(t, c)) continue;
      if (c.que == Pintado::TEXTO) { if (c.s.find_first_not_of("zZ") != std::string::npos) textoMal("pisa", t, &c); continue; }
      if (c.x1 - c.x0 < 24 || c.y1 - c.y0 < 14) continue;  // adornos
      if (tripStampAt && (c.x1 - c.x0 + 1 == 2 * STAMP_R || c.x1 - c.x0 + 1 == 2 * STAMP_R - 4)) continue;  // el mango del sello, que cae por detras
      if (!dentroDe(t, c)) textoMal("caja", t, &c);
      if (c.que == Pintado::CAJA && cx >= c.x0 && cx <= c.x1 && cy >= c.y0 && cy <= c.y1) break;  // la suya: tapa lo demas
    }
  }
}
