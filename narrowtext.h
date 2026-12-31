#pragma once
// El lienzo, con letra estrecha. Las letras de la libreria solo crecen por enteros: del tamaño 2 (12 px por letra, 10 la rusa)
// se pasa al 1 (6), que no se lee. Entre medias, el mismo alto y menos ancho: la latina con las columnas mas finas y la rusa
// con las letras mas juntas. Lo pone fitText (text.ino) y se quita con setNarrow(0)
#include "fastcanvas.h"
namespace clasica {
#include <font/glcdfont.h>  // las columnas de la 5x7: la libreria no deja leer las suyas
}

#define NARROW_MIN 8  // por debajo, las letras se empastan

class NarrowCanvas : public FastCanvas {
public:
  using FastCanvas::FastCanvas;

  // px por letra, a tamaño 2: 11 a NARROW_MIN la latina; 0, la de siempre
  void setNarrow(uint8_t adv, bool latin = true) { adv_ = adv, latin_ = latin; }

  size_t write(uint8_t c) override {
    if (!adv_) return FastCanvas::write(c);
    if (!latin_) {  // cada letra son dos bytes: solo el segundo avanza
      const int16_t x = cursor_x;
      const size_t n = FastCanvas::write(c);
      if (cursor_x != x && _u8g2_char_width < 5) cursor_x--;  // las de cinco columnas (Ш, Ж, Ы) ya van pegadas a la siguiente
      return n;
    }
    static const uint8_t COL[][5] = { { 2, 1, 1, 1, 2 }, { 2, 1, 2, 1, 2 }, { 2, 1, 2, 2, 2 }, { 2, 2, 2, 2, 2 } };  // 8, 9, 10 y 11, con 1 px detras
    int16_t x = cursor_x;
    for (int i = 0; i < 5; x += COL[adv_ - NARROW_MIN][i++])
      for (int j = 0; j < 8; j++)
        if (clasica::font[c * 5 + i] >> j & 1) fillRect(x, cursor_y + 2 * j, COL[adv_ - NARROW_MIN][i], 2, textcolor);
    cursor_x += adv_;
    return 1;
  }

private:
  uint8_t adv_ = 0;
  bool latin_ = true;
};
