#ifndef SERVICES_H
#define SERVICES_H

#include "esp_err.h"

esp_err_t send_pressure(int pressure_daily, int pressure_weekly);

#endif
