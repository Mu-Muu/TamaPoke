// Texto: tamano, cursor, fuente china y medida.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

// ---------- texto: tamano y cursor (preparado para fuentes CJK) ----------
// La fuente clasica ancla el cursor en la ESQUINA SUPERIOR del texto, y las 74
// coordenadas Y del codigo estan escritas asi. Las fuentes U8g2 lo anclan en la
// LINEA BASE (drawChar hace curY = y - baseline*size), asi que al cambiar de
// fuente todo el texto subiria. setCur() compensa esa diferencia en un solo
// sitio, para que la Y siga significando "arriba" con cualquier fuente.
//
// setSize() existe porque la libreria tiene textsize_x protegido y la bajada
// depende de la escala activa.
//
// Con la fuente clasica gFontAscent es 0, asi que setCur(x,y) es exactamente
// setCur(x,y): esto no mueve un pixel en los seis idiomas actuales.

// --- fuente china ---
// El latino es la 5x7 clasica: a tamano n mide 7n px de alto. El chino es una
// fuente U8g2 que solo escala por enteros, asi que con una sola de 16 px el
// tamano 3 (21 px en latino) se quedaba en 16 y los titulos salian pequenos.
// Con dos alturas, 12 y 16 px, cada tamano coge la combinacion fuente x escala
// mas cercana a 7n: 2 -> 16, 3 -> 12x2 = 24, 4 -> 16x2 = 32...
//
// Se probo una fuente realmente negrita (b10_b) y NO sirve a este tamano: los
// trazos se juntan y pierden detalle. Se usan las WenQuanYi finas y el trazo se
// compensa en printT() repintando 1 px desplazado (pseudo-negrita).
// Son las mismas WenQuanYi de las wqy*_t_gb2312 de U8g2, pero recortadas a los
// caracteres que de verdad se pintan (textos de i18n.cpp y los 1025 nombres):
// unos 80 KB en vez de 500, y con los que GB2312 no tenia (椪 de Ogerpon).
// Se regeneran con tools/make_zh_font.py al cambiar textos o nombres. El
// ascenso y el alto de cada una se miden en applyLangFont().

// los nombres de los sitios traen sus letras en la tarjeta (tripName): nameFont(&n) antes de medirlo y pintarlo, y
// nameFont(nullptr) despues. Salen de las mismas que las de la placa: el ascenso es el mismo
static const uint8_t *gName16 = nullptr, *gName12 = nullptr;
void nameFont(const TripName *n) {
  gName16 = n ? n->f16 : nullptr;
  gName12 = n ? n->f12 : nullptr;
  if (gCjkFont) setSize(gReqSize);
}

void setSize(uint8_t n) {
  gReqSize = n;
  if (!gCjkFont) {
    gTextSize = n;
    gfx->setTextSize(n);
    gFontAscent = gCyrFont ? gAscCyr * n : 0;
    return;
  }
  // la fuente y la escala cuya altura mas se acerca a la del latino (7n px)
  int objetivo = 7 * n, mejorErr = 1000;
  bool chica = false;
  uint8_t escala = 1;
  for (uint8_t k = 1; k <= 4; k++) {
    for (int alto : { 16, 12 }) {  // a igual distancia, la de 16 (se lee mejor)
      if (alto == 12 && (gName16 ? !gName12 : gLang == LANG_KO)) continue;  // la de 12 px no trae hangul
      int err = abs(alto * k - objetivo);
      if (err < mejorErr) { mejorErr = err; chica = (alto == 12); escala = k; }
    }
  }
  if (gName16) gfx->setFont(chica ? gName12 : gName16);
  else gfx->setFont(chica ? CJK_FONT_ZH_S : CJK_FONT_ZH);
  gTextSize = escala;
  // la letra queda centrada en los 7n px de la latina: asi lo que esta puesto a mano para una vale para la otra
  gFontAscent = (chica ? gAsc12 : gAsc16) * escala - ((chica ? gAlt12 : gAlt16) * escala - objetivo) / 2;
  gfx->setTextSize(escala);
}

void setCur(int x, int y) {
  gfx->setCursor(x, y + gFontAscent);
}

// Fija la fuente del idioma activo. Es el UNICO sitio que la toca: el resto del
// codigo dibuja igual para todos los idiomas gracias a textW()/setCur().
//
// El ascenso se mide en vez de codificarlo: getTextBounds() devuelve y1 como
// desplazamiento del borde superior respecto al cursor, negativo con las fuentes
// U8g2 (que anclan en la linea base). Asi setCur() puede seguir tratando la Y
// como "arriba" sea cual sea la fuente, sin constantes magicas por fuente.
void applyLangFont() {
  gCjkFont = LANG_IS_CJK(gLang);
  gCyrFont = LANG_IS_CYR(gLang);
  if (gCyrFont) {
    // ruso: la 5x8 cirilica escala por enteros como la latina (setSize() la
    // trata igual). El ascenso se mide con la Й, la letra mas alta: su breve
    // deja la linea base 7 px bajo el borde de arriba, como en la 5x7 latina,
    // asi que la Y de setCur() significa lo mismo y la breve no se sale por arriba.
    gfx->setFont(CYR_FONT);
    gfx->setUTF8Print(true);
    int16_t x1, y1;
    uint16_t w, h;
    gfx->setTextSize(1);
    gfx->getTextBounds("\xD0\x99", 0, 0, &x1, &y1, &w, &h);  // Й en UTF-8
    gAscCyr = -y1;
    setSize(gReqSize);
    return;
  }
  if (!gCjkFont) {
    gfx->setFont();            // 5x7 clasica, CP437: la Y ya es el borde superior
    gfx->setUTF8Print(false);
    gFontAscent = 0;
    return;
  }
  gfx->setUTF8Print(true);     // las cadenas CJK son UTF-8 multibyte
  int16_t x1, y1;
  uint16_t w, h;
  gfx->setTextSize(1);
  gfx->setFont(CJK_FONT_ZH_S);
  gfx->getTextBounds("\xE4\xB8\xAD", 0, 0, &x1, &y1, &w, &h);  // 中 en UTF-8; no con la "A": es 2 o 3 px mas baja
  gAsc12 = -y1, gAlt12 = h;    // y1 negativo: subir desde la linea base
  gfx->setFont(CJK_FONT_ZH);
  gfx->getTextBounds("\xE4\xB8\xAD", 0, 0, &x1, &y1, &w, &h);
  gAsc16 = -y1, gAlt16 = h;
  setSize(gReqSize);           // vuelve a la fuente y escala del tamano activo
}

// ---------- medida de texto (preparado para fuentes CJK) ----------
// La fuente clasica de Arduino_GFX avanza 6 px por caracter a tamano 1, y la UI
// centraba con strlen(s)*6*n a pelo. Eso solo vale para un byte por caracter y
// ancho fijo: con una fuente U8g2 para japones/coreano/chino, ni strlen() cuenta
// caracteres (UTF-8 es multibyte) ni todos miden lo mismo. Centralizarlo aqui es
// lo que permitira anadir esos idiomas sin tocar cada punto de dibujado.
//
// Para la fuente clasica devuelve EXACTAMENTE la misma cuenta que habia antes,
// asi que este cambio no mueve un pixel en los seis idiomas actuales.
uint16_t textW(const char *s, uint8_t size) {
  if (gCyrFont) {  // monoespaciada: letras (no bytes: el cirilico ocupa 2 en UTF-8) x 5 px
    uint16_t n = 0;
    for (const char *c = s; *c; c++)
      if (((uint8_t)*c & 0xC0) != 0x80) n++;  // los bytes de continuacion no cuentan
    return n * CYR_ADV * size;
  }
  if (!gCjkFont) return (uint16_t)strlen(s) * 6 * size;
  // en chino la fuente depende del tamano: se mide con la de `size` y se
  // deja puesta la que estaba
  uint8_t antes = gReqSize;
  setSize(size);
  int16_t x1, y1;
  uint16_t w, h;
  gfx->getTextBounds(s, 0, 0, &x1, &y1, &w, &h);
  setSize(antes);
  return w;
}

// x del cursor para dejar el texto centrado en CX
int centerX(const char *s, uint8_t size) { return CX - textW(s, size) / 2; }

// Imprime respetando la fuente activa. Con la CJK repinta el texto desplazado
// 1 px: la unifont a escala reducida deja trazos de 1 px y se ve tenue, y una
// fuente de verdad negrita a este tamano junta los trazos y estropea los kana.
// Repintar engorda el trazo sin deformar el glifo. Probado en placa por
// usakomint, que comparo las dos opciones en japones.
// El teclado de apodos es solo alfabeto (se deja asi a proposito), de modo que
// aqui nunca hay CJK y no hace falta engordar nada.
void printT(char c) { gfx->print(c); }

void printT(const char *s) {
  if (gCjkFont) {
    int16_t x = gfx->getCursorX(), y = gfx->getCursorY();
    gfx->print(s);
    gfx->setCursor(x + 1, y);
  }
  gfx->print(s);
}

// ---------- que quepa ----------

// lo que deja el cristal redondo a un texto de alto h que empieza en y
int roomAt(int y, int h) {
  int dy = max(abs(y - CY), abs(y + h - CY));
  return dy >= 231 ? 0 : 2 * (int)sqrtf(231 * 231 - dy * dy) - 4;  // 231: el papel de pageBlank
}

// el ancho de una caja para un texto de w px: el suyo de siempre o lo que pida, sin salirse del cristal
int boxFor(int base, int w) { return min(420, max(base, w + 28)); }

// el mayor tamaño, de `size` para abajo, al que cabe en w px
uint8_t fitSize(const char *s, uint8_t size, int w) {
  while (size > 1 && textW(s, size) > w) size--;
  return size;
}

// lo que mide s con la letra estrecha (narrowtext.h) a `a` px por letra, con 2 px detras como textW
static int narrowW(const char *s, int a) {
  if (!gCyrFont) return strlen(s) * a + 1;
  int w = 1;
  while (*s) {
    const char l[3] = { s[0], (uint8_t)s[0] >= 0xC0 ? s[1] : '\0', '\0' };  // una letra: uno o dos bytes
    int16_t x1, y1;
    uint16_t lw, lh;
    gfx->getTextBounds(l, 0, 0, &x1, &y1, &lw, &lh);
    w += a + (lw >= CYR_ADV * gTextSize);  // las de cinco columnas no se juntan
    s += strlen(l);
  }
  return w;
}

// los px por letra a los que cabe en w con el alto del tamaño 2; 0: ni asi
static uint8_t narrowFor(const char *s, int w) {
  if (gCjkFont) return 0;
  const int full = 2 * (gCyrFont ? CYR_ADV : 6);
  for (int a = full - 1; a >= (gCyrFont ? full - 1 : NARROW_MIN); a--)
    if (narrowW(s, a) <= w) return a;
  return 0;
}

// en una linea de w px, como si fuera de tamaño `size`: mas pequeño si no cabe (antes de bajar al 1, que casi no se lee,
// estrechando la letra) y, si ni asi (un nombre larguisimo), recortado
static void fitLine(const char *s, int x, int y, int w, uint8_t size, bool centro) {
  const uint8_t z = fitSize(s, size, w);
  const uint8_t a = z == 1 && size > 1 ? narrowFor(s, w) : 0;
  if (a) {
    setSize(2);
    setCur(centro ? x - (narrowW(s, a) - 2) / 2 : x, y + 7 * (size - 2) / 2);
    gfx->setNarrow(a, !gCyrFont);
    printT(s);
    gfx->setNarrow(0);
    return;
  }
  char b[128];
  if (textW(s, z) > w) {
    snprintf(b, sizeof(b) - 2, "%s", s);
    size_t n = strlen(b);
    do {
      do n--;
      while (n && (gCjkFont || gCyrFont) && ((uint8_t)b[n] & 0xC0) == 0x80);  // la letra entera (UTF-8)
      strcpy(b + n, "..");
    } while (n && textW(b, z) > w);
    s = b;
  }
  setSize(z);
  setCur(centro ? x - textW(s, z) / 2 : x, y + 7 * (size - z) / 2);
  printT(s);
}
void fitText(const char *s, int cx, int y, int w, uint8_t size) { fitLine(s, cx, y, w, size, true); }
void fitLeft(const char *s, int x, int y, int w, uint8_t size) { fitLine(s, x, y, w, size, false); }

// lo parte en dos por el espacio mas centrado y devuelve la segunda linea (nullptr: no tiene por donde)
char *splitText(char *s) {
  int mid = strlen(s) / 2, best = -1;
  for (int i = 1; s[i]; i++)
    if (s[i] == ' ' && s[i + 1] && (best < 0 || abs(i - mid) < abs(best - mid))) best = i;
  if (best < 0) return nullptr;
  s[best] = 0;
  return s + best + 1;
}

// el papel de cada pagina: el circulo claro, y fuera de el, negro
void pageBlank() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
}
void pageTitle(const char *t, int size, int y) {  // y su titulo, centrado
  pageBlank();
  gfx->setTextColor(UI_INK);
  setSize(size);
  setCur(centerX(t, size), y);
  printT(t);
}

// Pantallas que solo cambian con un toque (o con un dato que cambia muy de vez en cuando):
// mientras su "clave" no cambie no se repintan ni se vuelcan por QSPI.
static bool staticScreen() {
  if (pet.awaitingStarter()) return true;
  if (restActive() || restUiOpen()) return true;
  if (pageOn() >= 0) return false;  // gestionan su propio repintado
  if (kbOpen || clockOpen) return true;
  return cardOpen && cardPage != 0;  // la pagina 0 tiene el retrato animado
}
static uint32_t mixKey(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t screenKey() {
  uint32_t h = 2166136261u;
  bool starter = pet.awaitingStarter();
  if (!starter && (restActive() || restUiOpen())) return restScreenKey();
  h = mixKey(h, starter ? 1 + starterAskRestore * 1000 : kbOpen ? 2 : clockOpen ? 3 + statsOpen * 100 : 4 + cardPage);
  h = mixKey(h, sdEpoch);
  if (starter) h = mixKey(h, gLang);
  h = mixKey(h, toastMsg && timeLeft(toastUntil) ? (uint32_t)(uintptr_t)toastMsg : 0);
  if (kbOpen) {
    h = mixKey(h, nameLen);
    for (int i = 0; i < nameLen; i++) h = mixKey(h, (uint8_t)nameBuf[i]);
  } else if (clockOpen) {
    h = mixKey(h, pet.lastSeenEpoch / 60);  // la hora que se enseña
    h = mixKey(h, audioEnabled());
    h = mixKey(h, audioVolume());  // alto/medio/bajo: sin esto el boton no cambiaba hasta el minuto siguiente
    h = mixKey(h, userDim);
    h = mixKey(h, tempF);
    h = mixKey(h, clock12);  // 24 h / 12 h: sin esto no cambiaba hasta el minuto siguiente
    h = mixKey(h, yardView);
    h = mixKey(h, batAlways);
    h = mixKey(h, gLang);
    // el menu de la copia: sin esto solo cambiaba al cambiar el minuto
    h = mixKey(h, backupAsk);
    h = mixKey(h, tripFilesKey());
    h = mixKey(h, playTimerPhase() != PT_OFF ? 1 : 0);  // candado verde/blanco
  } else if (cardOpen) {
    for (uint32_t v : { (uint32_t)pet.speciesId, (uint32_t)pet.shiny, (uint32_t)pet.ageMinutes, (uint32_t)pet.streak,
                        (uint32_t)pet.bestStreak, (uint32_t)pet.bond, (uint32_t)pet.medals, (uint32_t)pet.weight,
                        (uint32_t)pet.trAtk, (uint32_t)pet.trDef, (uint32_t)pet.trSpe, (uint32_t)pet.geneAtk,
                        (uint32_t)pet.geneDef, (uint32_t)pet.geneSpe, (uint32_t)pet.careMistakes,
                        (uint32_t)pet.fullness, (uint32_t)pet.joy, (uint32_t)pet.energy, (uint32_t)pet.hygiene,
                        (uint32_t)pet.stepsToday, (uint32_t)gLang })
      h = mixKey(h, v);
    for (const char *c = pet.nick; *c; c++) h = mixKey(h, (uint8_t)*c);
  }
  return h;
}
