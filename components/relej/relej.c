#include "relej.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define  RELEJ_GPIO GPIO_NUM_16

static const char *TAG = "RELEJ";

esp_err_t relej_init(void){
  gpio_config_t config = {
    .pin_bit_mask = 1ULL << RELEJ_GPIO,
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
  };

  esp_err_t err = gpio_config(&config);

  if(err != ESP_OK){
    ESP_LOGE(TAG, "Greska pri konfiguraciji GPIO016: %s", esp_err_to_name(err));
    return err;
  }

  err = gpio_set_level(RELEJ_GPIO, 1);

  if(err != ESP_OK){
    ESP_LOGE(TAG, "Greska pri iskljucivanju releja: %s", esp_err_to_name(err));
    return err;
  }

  ESP_LOGI(TAG, "Prirodno Otvoren Relej inicijalizovan na GPIO16.");
  return ESP_OK;
}

esp_err_t relej_on(void){
  ESP_LOGI(TAG, "Ukljucujem Relej.");
  return gpio_set_level(RELEJ_GPIO, 1);
}

esp_err_t relej_off(void){
  ESP_LOGI(TAG, "Iskljucujem Relej.");
  return gpio_set_level(RELEJ_GPIO, 1);
}
