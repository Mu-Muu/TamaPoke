#pragma once
// El lienzo de siempre, pero con un volcado mas rapido: mientras el DMA manda un trozo, la CPU va preparando el siguiente
// en otro bufer (Arduino_GFX espera parada a que salga cada uno). Los mismos bytes, en el mismo orden.
// El bus se crea compartido (is_shared_interface): los datos van por un segundo dispositivo del mismo SPI
#include <Arduino_GFX_Library.h>
#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>
#include "flushswap.h"

#define FLUSH_PX 1024  // pixeles por trozo, como la libreria: 2 KB cada bufer

class FastCanvas : public Arduino_Canvas {
public:
  FastCanvas(int16_t w, int16_t h, Arduino_TFT *tft, int8_t csPin) : Arduino_Canvas(w, h, tft), panel_(tft), cs_((gpio_num_t)csPin) {}

  bool begin(int32_t speed) override {
    if (!Arduino_Canvas::begin(speed)) return false;
    spi_device_interface_config_t c = {};
    c.command_bits = 8;
    c.address_bits = 24;
    c.clock_source = SPI_CLK_SRC_DEFAULT;
    c.clock_speed_hz = speed;
    c.spics_io_num = -1;
    c.flags = SPI_DEVICE_HALFDUPLEX;
    c.queue_size = 1;
    for (auto &b : buf_) b = (uint32_t *)heap_caps_aligned_alloc(16, FLUSH_PX * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    fast = buf_[0] && buf_[1] && spi_bus_add_device(SPI2_HOST, &c, &dev_) == ESP_OK;
    if (!fast) {
      Serial.println("pantalla: sin volcado rapido, queda el de la libreria");
      for (auto &b : buf_) { heap_caps_free(b); b = nullptr; }
    }
    return true;
  }

  void (*onTop)() = nullptr;  // lo ultimo que se dibuja, sobre cualquier pantalla (el aviso)

  void flush(bool force = false) override {
    if (onTop) onTop();
    if (fast && send()) return;
    if (fast) Serial.println("pantalla: fallo el volcado rapido, sigue el de la libreria");  // y este frame, entero otra vez
    fast = false;
    Arduino_Canvas::flush(force);
  }

private:
  bool send() {
    panel_->startWrite();
    panel_->writeAddrWindow(0, 0, WIDTH, HEIGHT);
    panel_->endWrite();
    if (spi_device_acquire_bus(dev_, portMAX_DELAY) != ESP_OK) return false;
    bool ok = true;
    spi_transaction_ext_t t = {};
    t.base.flags = SPI_TRANS_MODE_QIO;
    t.base.cmd = 0x32;
    t.base.addr = 0x003C00;
    const uint16_t *px = _framebuffer;
    uint32_t left = (uint32_t)WIDTH * HEIGHT, n = min(left, (uint32_t)FLUSH_PX);
    uint8_t b = 0;
    flushSwap(buf_[0], px, n);
    gpio_set_level(cs_, 0);
    while (n) {
      t.base.tx_buffer = buf_[b];
      t.base.length = n * 16;
      if (spi_device_polling_start(dev_, &t.base, portMAX_DELAY) != ESP_OK) { ok = false; break; }
      px += n;
      left -= n;
      n = min(left, (uint32_t)FLUSH_PX);
      b ^= 1;
      if (n) flushSwap(buf_[b], px, n);
      ok &= spi_device_polling_end(dev_, portMAX_DELAY) == ESP_OK;
      t.base.flags = SPI_TRANS_MODE_QIO | SPI_TRANS_VARIABLE_CMD | SPI_TRANS_VARIABLE_ADDR | SPI_TRANS_VARIABLE_DUMMY;
    }
    gpio_set_level(cs_, 1);
    spi_device_release_bus(dev_);
    return ok;
  }

  bool fast = false;
  Arduino_TFT *panel_;
  gpio_num_t cs_;
  spi_device_handle_t dev_ = nullptr;
  uint32_t *buf_[2] = {};
};
