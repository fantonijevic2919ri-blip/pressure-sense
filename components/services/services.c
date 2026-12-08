#include <stdio.h>
#include "services.h"
#include "http_client.h"
#include "esp_log.h"

#define DEVICE_LICENCE "ESP32_LICENSE-451"

static const char *TAG = "SERVICES";

esp_err_t send_pressure(int pressure_daily, int pressure_weekly){
  char json_data[128];
  int length = snprintf(
			json_data,
			sizeof(json_data),
			"{\"licence\":\"%d\","
			"\"sensorType\":%d,"
			"\"pressure\":%d,"
			DEVICE_LICENCE,
			0,
			pressure_daily,
			pressure_weekly);
  if(length < 0 || length >= sizeof(json_data)){
    ESP_LOGE(TAG, "Gresla pri formiranju JSON podatka");
    return ESP_FAIL;
  }
  return https_client_send_sensor_data(json_data, length);
}
