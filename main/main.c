#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include <esp_log.h>
#include "esp_err.h"

#include <hx711.h>
#include "nvs.h"
#include "relej.h"
#include "wifi_manager.h"
#include "http_client.h"
#include "services.h"

static const char *TAG = "MAIN";
static QueueHandle_t sensor_queue = NULL;
static QueueHandle_t data_queue = NULL;

typedef struct{
  int pressure_daily;
  int pressure_weekly;
} sensor_data_t;

void hello_task(void *pvParameter) {
  int32_t data, clean_data, relej_rad = 0;
  int avg_week = 0, avg_day = 0, total_week = 0, total_day = 0, week = 2, day = 4;
    while (1) {
      if(xQueueReceive(sensor_queue, &data, portMAX_DELAY) == pdTRUE){
	clean_data = data/141400;
	ESP_LOGI(TAG, "Current Pressure:  %dkPa", clean_data);
	if(day){
	  total_day += clean_data; day--;
	}else{
	  avg_day = total_day / 4;
	  total_week += avg_day;
	  week --; day = 4; total_day = 0;
	  ESP_LOGI(TAG, "Daily average:  %dkPa", avg_day);
	}
	if(!week){
	  avg_week = total_week / 2;
	  week = 2; total_week = 0;
	  ESP_LOGI(TAG, "Daily average:  %dkPa", avg_day);
	  ESP_LOGI(TAG, "Weekly average:  %dkPa", avg_week);
	  sensor_data_t json_data = {
	    .pressure_daily  = avg_day,
	    .pressure_weekly = avg_week};
	  xQueueOverwrite(data_queue, &json_data);
	}
	if(avg_week > 0 && avg_day*1.0 < 0.9 * avg_week) relej_on();
	else relej_off();
	
      }else
	ESP_LOGI(TAG, "Sorry Boss! No data");
      vTaskDelay(1000 / portTICK_PERIOD_MS); // Delay for 1 second
    }
}

void pull_raw_hx711_task(void *pvParameters){
  hx711_t raw = {
    .dout = CONFIG_EXAMPLE_DOUT_GPIO,
    .pd_sck = CONFIG_EXAMPLE_PD_SCK_GPIO,
    .gain = HX711_GAIN_A_64
  };

  //device init
  ESP_ERROR_CHECK(hx711_init(&raw));

  //read from device
  while(1){
    esp_err_t r = hx711_wait(&raw, 1000);
    if(r != ESP_OK){
      ESP_LOGE(TAG, "Uredjaj nije pronadjen: %d (%s)\n", r, esp_err_to_name(r));
      continue;
    }
    int32_t raw_data;
    r= hx711_read_average(&raw, CONFIG_EXAMPLE_AVG_TIMES, &raw_data);
    if(r != ESP_OK){
      ESP_LOGE(TAG, "Podaci nisu mogli biti ocitani: %d (%s)\b", r, esp_err_to_name(r));
      continue;
    }
    
    xQueueSend(sensor_queue, &raw_data, portMAX_DELAY);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

static void http_task(void *pvParameteres){
  sensor_data_t recieve_data;
  while(1){
    if(xQueueReceive(data_queue,
		     &recieve_data,
		     portMAX_DELAY) == pdTRUE){
      if(wifi_manager_is_connected()){
	ESP_LOGI(TAG, "Wi-Fi status: povezan");
	esp_err_t err = send_pressure(recieve_data.pressure_daily,
				      recieve_data.pressure_weekly);
	if(err == ESP_OK)
	  ESP_LOGI(TAG, "Podaci su uspesno preneti");
	else
	  ESP_LOGE(TAG, "Slanje podataka neuspesno: %s", esp_err_to_name(err));
      }
      else
	ESP_LOGW(TAG, "Wi-Fi nije povezan. Podaci nisu poslati");
    }
  }
}

void app_main(void) {
  //sensor_queue = xQueueCreate(10, sizeof(int32_t));
  esp_err_t err;
  err = initialize_nvs();

  if(err == ESP_OK)
    ESP_LOGI(TAG, "NVS je inicijalizovan.");
  else{
    ESP_LOGE(TAG, "Ne mogu da inici NVS");
    return;
  }

  ESP_ERROR_CHECK(wifi_manager_init());
  ESP_ERROR_CHECK(wifi_manager_start());
  ESP_LOGI(TAG, "Celam WiFi konekciju...");

  err = wifi_manager_wait_connected(15000);
  if(err == ESP_OK)
    ESP_LOGI(TAG, "Wi-Fi je poveyan, uredjaj ima adresu.");
  else
    ESP_LOGW(TAG, "Wi-Fi jos nije povezan");
  
  sensor_queue = xQueueCreate(10, sizeof(int32_t));
  data_queue = xQueueCreate(1, sizeof(sensor_data_t));

  if(sensor_queue == NULL){
    ESP_LOGE(TAG, "Ne mogu da kreiram red za podatak");
    return;
  }
  
    // Create task on Core 0 with priority 2
    xTaskCreate(hello_task, "hello_task", 2048, NULL, 2, NULL);
    xTaskCreate(pull_raw_hx711_task, "temp_task", 2048, NULL, 2, NULL);
    BaseType_t http_task_status = xTaskCreate(
        http_task,
        "http_task",
        8192,
        NULL,
        4,
        NULL);

    if (http_task_status != pdPASS)
    {
        ESP_LOGE(TAG, "Ne mogu da kreiram http_task.");
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "FreeRTOS zadaci su uspesno pokrenuti.");
}
