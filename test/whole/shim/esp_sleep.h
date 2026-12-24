#pragma once
#include <stdint.h>
#include "driver/gpio.h"
#include "esp_system.h"
inline void esp_sleep_enable_gpio_wakeup() {}
void esp_sleep_enable_timer_wakeup(uint64_t us);
void esp_light_sleep_start();
