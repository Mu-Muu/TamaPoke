#pragma once
#include <stdint.h>
enum gpio_num_t : int {};
enum gpio_int_type_t { GPIO_INTR_NEGEDGE = 2, GPIO_INTR_LOW_LEVEL = 4 };
inline int gpio_wakeup_enable(gpio_num_t, gpio_int_type_t) { return 0; }
inline int gpio_wakeup_disable(gpio_num_t) { return 0; }
inline int gpio_set_intr_type(gpio_num_t, gpio_int_type_t) { return 0; }
int gpio_set_level(gpio_num_t pin, uint32_t v);
