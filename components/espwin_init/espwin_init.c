#include "espwin_init.h"
#include "esp_log.h"

static const char *TAG = "espwin_init";

esp_err_t espwin_init_system(void) {
    ESP_LOGI(TAG, "System initialization");
    return ESP_OK;
}

