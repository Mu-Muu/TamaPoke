// fastcanvas.h con un SPI de mentira: por el cable sale lo mismo que con la libreria (Arduino_ESP32QSPI::writePixels)
#include "framework.h"
#include "shim/Arduino.h"
#include <algorithm>
#include <set>
#include <vector>

namespace volcado {
using std::min;

// ---- lo justo de Arduino_GFX y de ESP-IDF ----
struct Arduino_TFT {
  int abiertos = 0, ventanas = 0;
  int16_t v[4] = {};
  void startWrite() { abiertos++; }
  void endWrite() { abiertos--; }
  void writeAddrWindow(int16_t x, int16_t y, uint16_t w, uint16_t h) {
    CHECK_EQ(abiertos, 1);
    ventanas++;
    v[0] = x, v[1] = y, v[2] = w, v[3] = h;
  }
};
struct Arduino_Canvas {
  int16_t WIDTH, HEIGHT;
  uint16_t *_framebuffer = nullptr;
  int lentos = 0;
  Arduino_Canvas(int16_t w, int16_t h, Arduino_TFT *) : WIDTH(w), HEIGHT(h) {}
  virtual ~Arduino_Canvas() {}
  virtual bool begin(int32_t) { return true; }
  virtual void flush(bool = false) { lentos++; }
};
typedef int gpio_num_t;
typedef int esp_err_t;
typedef int *spi_device_handle_t;
enum { ESP_OK = 0, SPI2_HOST = 1, SPI_CLK_SRC_DEFAULT = 4, SPI_DEVICE_HALFDUPLEX = 16, MALLOC_CAP_DMA = 1, MALLOC_CAP_INTERNAL = 2 };
enum { SPI_TRANS_MODE_QIO = 1, SPI_TRANS_VARIABLE_CMD = 2, SPI_TRANS_VARIABLE_ADDR = 4, SPI_TRANS_VARIABLE_DUMMY = 8 };
struct spi_device_interface_config_t { int command_bits, address_bits, clock_source, clock_speed_hz, spics_io_num, flags, queue_size; };
struct spi_transaction_t { uint32_t flags; uint16_t cmd; uint64_t addr; size_t length; const void *tx_buffer; };
struct spi_transaction_ext_t { spi_transaction_t base; uint8_t command_bits, address_bits, dummy_bits; };

static std::vector<uint8_t> cable;  // lo que ve el panel con CS bajo
static int cs = 1, cogido = 0, reservas = 0, sinMemoria = 0, fallaEn = 0, envios = 0;
static const spi_transaction_t *saliendo = nullptr;
static int elDispositivo;

// en la placa el lienzo vive siempre y no devuelve lo suyo; aqui se suelta entre pruebas
static struct Reservado {
  std::set<void *> v;
  void suelta() { for (void *p : v) free(p); v.clear(); }
  ~Reservado() { suelta(); }
} reservado;
static void *heap_caps_aligned_alloc(size_t, size_t n, int) {
  if (sinMemoria && !--sinMemoria) return nullptr;
  reservas++;
  return *reservado.v.insert(malloc(n)).first;
}
static void heap_caps_free(void *p) { if (p) { reservas--; CHECK(reservado.v.erase(p)); free(p); } }
static esp_err_t spi_bus_add_device(int, const spi_device_interface_config_t *c, spi_device_handle_t *d) {
  CHECK(c->command_bits == 8 && c->address_bits == 24 && c->clock_speed_hz == 80000000 && c->spics_io_num == -1);
  *d = &elDispositivo;
  return ESP_OK;
}
static esp_err_t spi_device_acquire_bus(spi_device_handle_t, uint32_t) { cogido++; return ESP_OK; }
static void spi_device_release_bus(spi_device_handle_t) { cogido--; }
static void gpio_set_level(gpio_num_t pin, int n) { CHECK_EQ(pin, 12); CHECK(!saliendo); cs = n; }
static esp_err_t spi_device_polling_start(spi_device_handle_t, spi_transaction_t *t, uint32_t) {
  CHECK(!saliendo && cs == 0 && cogido == 1);
  if (++envios == fallaEn) return 1;
  const uint32_t sigue = SPI_TRANS_MODE_QIO | SPI_TRANS_VARIABLE_CMD | SPI_TRANS_VARIABLE_ADDR | SPI_TRANS_VARIABLE_DUMMY;
  if (envios == 1) CHECK(t->flags == SPI_TRANS_MODE_QIO && t->cmd == 0x32 && t->addr == 0x003C00);
  else CHECK_EQ(t->flags, sigue);  // sin orden ni direccion: solo datos
  CHECK(t->length % 16 == 0 && t->length <= 1024 * 16);
  saliendo = t;
  return ESP_OK;
}
// los datos se miran al acabar: si alguien toca el bufer mientras sale, se ve
static esp_err_t spi_device_polling_end(spi_device_handle_t, uint32_t) {
  CHECK(saliendo);
  const uint8_t *b = (const uint8_t *)saliendo->tx_buffer;
  cable.insert(cable.end(), b, b + saliendo->length / 8);
  saliendo = nullptr;
  return ESP_OK;
}
#include "../fastcanvas.h"
}  // namespace volcado
using namespace volcado;

static void limpia() { reservado.suelta(); cable.clear(); cs = 1; cogido = reservas = sinMemoria = fallaEn = envios = 0; saliendo = nullptr; }

static std::vector<uint16_t> dibujo() {
  std::vector<uint16_t> px(466 * 466);
  uint32_t x = 7;
  for (uint16_t &p : px) p = (uint16_t)((x = x * 1664525 + 1013904223) >> 16);
  return px;
}

TEST(fastcanvas, manda_cada_pixel_una_vez_y_en_orden) {
  limpia();
  auto px = dibujo();
  Arduino_TFT panel;
  FastCanvas c(466, 466, &panel, 12);
  CHECK(c.begin(80000000));
  c._framebuffer = px.data();
  for (int k = 0; k < 2; k++) {
    cable.clear();
    envios = 0;
    c.flush();
    CHECK(panel.v[0] == 0 && panel.v[1] == 0 && panel.v[2] == 466 && panel.v[3] == 466);
    CHECK(cs == 1 && cogido == 0 && panel.abiertos == 0 && !saliendo);
    CHECK_EQ(cable.size(), px.size() * 2);
    size_t mal = 0;
    for (size_t i = 0; i < px.size() && cable.size() == px.size() * 2; i++)
      mal += cable[2 * i] != px[i] >> 8 || cable[2 * i + 1] != (px[i] & 0xFF);
    CHECK_EQ(mal, (size_t)0);
  }
  CHECK_EQ(c.lentos, 0);
}

TEST(fastcanvas, si_algo_falla_sigue_el_de_la_libreria) {
  auto px = dibujo();
  for (int falta = 1; falta <= 2; falta++) {  // sin sitio para un bufer
    limpia();
    sinMemoria = falta;
    Arduino_TFT panel;
    FastCanvas c(466, 466, &panel, 12);
    CHECK(c.begin(80000000));
    c._framebuffer = px.data();
    c.flush();
    CHECK(c.lentos == 1 && cable.empty() && reservas == 0);
  }
  limpia();
  fallaEn = 100;  // a mitad de un frame: ese frame sale entero por el otro camino, y los siguientes tambien
  Arduino_TFT panel;
  FastCanvas c(466, 466, &panel, 12);
  c.begin(80000000);
  c._framebuffer = px.data();
  c.flush();
  c.flush();
  CHECK(c.lentos == 2 && cs == 1 && cogido == 0 && envios == 100);
}
