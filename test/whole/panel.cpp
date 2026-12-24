// El CO5300 por dentro: ordenes, ventana y memoria. Solo hace caso de lo que le llega por el cable
#include "framework.h"
#include "board.h"
#include "shim/Arduino_GFX_Library.h"
#include "shim/driver/gpio.h"
#include "shim/driver/spi_master.h"

Panel gPanel;
#define COL0 6  // la columna 0 de la pantalla es la 6 de su memoria (TamaPoke.ino)
static uint8_t orden = 0;
static uint32_t nDatos = 0;
static uint16_t win[4] = { COL0, COL0 + PANEL_W - 1, 0, PANEL_H - 1 };  // x0, x1, y0, y1
static uint16_t cx, cy;
static uint8_t alto;

static void pixel(uint16_t v) {
  const int x = cx - COL0, y = cy;
  if (x >= 0 && x < PANEL_W && y < PANEL_H) gPanel.px[y][x] = v;
  gPanel.pixeles++;
  if (++cx > win[1]) {
    cx = win[0];
    if (++cy > win[3]) cy = win[2];
  }
}
static void dato(uint8_t d) {
  const uint32_t i = nDatos++;
  if ((orden == 0x2A || orden == 0x2B) && i < 4) {
    uint16_t &v = win[(orden - 0x2A) * 2 + i / 2];
    v = i % 2 ? v | d : d << 8;
    // el panel solo admite ventanas que empiezan en par y acaban en impar
    if (i == 3 && (win[(orden - 0x2A) * 2] % 2 || !(v % 2))) testFail(__FILE__, __LINE__, "ventana del panel que no es par");
  } else if (orden == 0x51) gPanel.brillo = d;
  else if (orden == 0x2C || orden == 0x3C) {
    if (i % 2) pixel(alto << 8 | d);
    else alto = d;
  }
}
static void ponOrden(uint8_t c) {
  orden = c;
  nDatos = 0;
  if (c == 0x2C) cx = win[0], cy = win[2], gPanel.volcados++, gVolcado.swap(gPintado), gPintado.clear();
}
void Arduino_ESP32QSPI::writeCommand(uint8_t c) { ponOrden(c); }
void Arduino_ESP32QSPI::write(uint8_t d) { dato(d); }

// el segundo dispositivo del mismo cable, por el que fastcanvas.h manda los pixeles
struct spi_device_t {};
static spi_device_t elDisp;
static const spi_transaction_t *saliendo = nullptr;
static int cs = 1;
esp_err_t spi_bus_add_device(int, const spi_device_interface_config_t *, spi_device_handle_t *d) { *d = &elDisp; return ESP_OK; }
esp_err_t spi_device_acquire_bus(spi_device_handle_t, uint32_t) { return ESP_OK; }
void spi_device_release_bus(spi_device_handle_t) {}
int gpio_set_level(gpio_num_t, uint32_t v) { cs = v; return 0; }
esp_err_t spi_device_polling_start(spi_device_handle_t, spi_transaction_t *t, uint32_t) {
  if (cs || saliendo) return ESP_FAIL;
  if (!(t->flags & SPI_TRANS_VARIABLE_CMD)) ponOrden(t->addr >> 8 & 0xFF);
  saliendo = t;
  return ESP_OK;
}
esp_err_t spi_device_polling_end(spi_device_handle_t, uint32_t) {
  const uint8_t *b = (const uint8_t *)saliendo->tx_buffer;
  for (size_t i = 0; i < saliendo->length / 8; i++) dato(b[i]);
  saliendo = nullptr;
  return ESP_OK;
}

void foto(const char *ppm) {
  FILE *f = fopen(ppm, "wb");
  if (!f) return;
  fprintf(f, "P6 %d %d 255\n", PANEL_W, PANEL_H);
  for (auto &fila : gPanel.px)
    for (uint16_t p : fila) {
      const uint8_t c[3] = { (uint8_t)((p >> 11) * 255 / 31), (uint8_t)((p >> 5 & 63) * 255 / 63), (uint8_t)((p & 31) * 255 / 31) };
      fwrite(c, 1, 3, f);
    }
  fclose(f);
}
