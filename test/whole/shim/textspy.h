// El lienzo que apunta que letras y que cajas se pintan en cada fotograma, para mirar que ningun texto se salga de la suya.
// Va por debajo de FastCanvas: el sketch no se entera
#pragma once
#include <canvas/Arduino_Canvas.h>
#include <string>
#include <vector>

struct Pintado {
  enum { TEXTO, CAJA, MARCO } que;    // CAJA: rellena (tapa lo de debajo); MARCO: solo el borde
  int x0, y0, x1, y1;                 // lo pintado de verdad, las dos esquinas incluidas
  std::string s;
  int lejos;                          // TEXTO: lo mas lejos del centro que cae una esquina de una letra
};
inline std::vector<Pintado> gPintado, gVolcado;  // lo que se va pintando, y lo del ultimo volcado al panel

class CanvasEspia : public Arduino_Canvas {
public:
  using Arduino_Canvas::Arduino_Canvas;
  void fillScreen(uint16_t c) { gPintado.clear(); Arduino_Canvas::fillScreen(c); }
  void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
    apuntaCaja(Pintado::CAJA, x, y, w, h);
    Arduino_Canvas::fillRoundRect(x, y, w, h, r, c);
  }
  void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
    apuntaCaja(Pintado::MARCO, x, y, w, h);
    Arduino_Canvas::drawRoundRect(x, y, w, h, r, c);
  }
  size_t write(uint8_t c) override {
    if (dentro_) return Arduino_Canvas::write(c);  // la apunta quien manda la frase: la letra estrecha no pasa por aqui
    abre();
    const size_t n = Arduino_Canvas::write(c);
    if (cierra()) { gPintado.push_back(letra_); gPintado.back().s = std::string(1, (char)c); }
    return n;
  }
  size_t write(const uint8_t *p, size_t n) override {
    frase_ = { Pintado::TEXTO, 9999, 9999, -9999, -9999, std::string((const char *)p, n), 0 };
    dentro_ = true;
    for (size_t i = 0; i < n; i++) {
      abre();
      write(p[i]);
      if (cierra()) junta(frase_, letra_), frase_.lejos = max(frase_.lejos, letra_.lejos);
    }
    dentro_ = false;
    if (frase_.x1 >= frase_.x0) gPintado.push_back(frase_);
    return n;
  }
  void writePixelPreclipped(int16_t x, int16_t y, uint16_t c) override { tinta(x, y, 1, 1); Arduino_Canvas::writePixelPreclipped(x, y, c); }
  void writeFillRectPreclipped(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) override { tinta(x, y, w, h); Arduino_Canvas::writeFillRectPreclipped(x, y, w, h, c); }
  void writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) override { tinta(x, y, 1, h); Arduino_Canvas::writeFastVLine(x, y, h, c); }
  void writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) override { tinta(x, y, w, 1); Arduino_Canvas::writeFastHLine(x, y, w, c); }

private:
  void abre() { letra_ = { Pintado::TEXTO, 9999, 9999, -9999, -9999, "", 0 }, escribe_ = true; }
  bool cierra() {  // ¿pinto algo?
    escribe_ = false;
    if (letra_.x1 < letra_.x0) return false;
    for (int px : { letra_.x0, letra_.x1 })
      for (int py : { letra_.y0, letra_.y1 }) letra_.lejos = max(letra_.lejos, (int)lroundf(hypotf(px - 232.5f, py - 232.5f)));
    return true;
  }
  static void junta(Pintado &a, const Pintado &b) {
    a.x0 = min(a.x0, b.x0), a.y0 = min(a.y0, b.y0), a.x1 = max(a.x1, b.x1), a.y1 = max(a.y1, b.y1);
  }
  void apuntaCaja(decltype(Pintado::que) que, int x, int y, int w, int h) {
    if (w > 0 && h > 0) gPintado.push_back({ que, x, y, x + w - 1, y + h - 1, "", 0 });
  }
  void tinta(int x, int y, int w, int h) {
    if (escribe_ && w > 0 && h > 0) junta(letra_, { Pintado::TEXTO, x, y, x + w - 1, y + h - 1, "", 0 });
  }
  bool escribe_ = false, dentro_ = false;
  Pintado letra_, frase_;
};
#define Arduino_Canvas CanvasEspia
