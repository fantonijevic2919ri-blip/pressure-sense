#ifndef RELEY_H
#define RELEY_H

#include <stdint.h>
#include "esp_err.h"

esp_err_t relej_init(void);
esp_err_t relej_on(void);
esp_err_t relej_off(void);

#endif
