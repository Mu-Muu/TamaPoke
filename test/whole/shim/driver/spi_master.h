// Lo que usa fastcanvas.h: los datos acaban en el panel de mentira (panel.cpp)
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "nvs.h"  // esp_err_t
typedef struct spi_device_t *spi_device_handle_t;
enum { SPI2_HOST = 1, SPI_CLK_SRC_DEFAULT = 4, SPI_DEVICE_HALFDUPLEX = 16 };
enum { SPI_TRANS_MODE_QIO = 1, SPI_TRANS_VARIABLE_CMD = 2, SPI_TRANS_VARIABLE_ADDR = 4, SPI_TRANS_VARIABLE_DUMMY = 8 };
struct spi_device_interface_config_t { int command_bits, address_bits, clock_source, clock_speed_hz, spics_io_num, flags, queue_size; };
struct spi_transaction_t { uint32_t flags; uint16_t cmd; uint64_t addr; size_t length; const void *tx_buffer; };
struct spi_transaction_ext_t { spi_transaction_t base; uint8_t command_bits, address_bits, dummy_bits; };
esp_err_t spi_bus_add_device(int, const spi_device_interface_config_t *, spi_device_handle_t *);
esp_err_t spi_device_acquire_bus(spi_device_handle_t, uint32_t);
void spi_device_release_bus(spi_device_handle_t);
esp_err_t spi_device_polling_start(spi_device_handle_t, spi_transaction_t *, uint32_t);
esp_err_t spi_device_polling_end(spi_device_handle_t, uint32_t);
