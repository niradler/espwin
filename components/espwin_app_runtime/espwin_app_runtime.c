#include "espwin_app_runtime.h"
#include "esp_log.h"

static const char *TAG = "app_runtime";

esp_err_t espwin_app_runtime_init(void) {
    ESP_LOGI(TAG, "Initializing app runtime");
    return ESP_OK;
}

esp_err_t espwin_app_load_and_run(const char *app_path) {
    ESP_LOGI(TAG, "Loading app: %s", app_path);
    ESP_LOGW(TAG, "ELF loader not yet implemented - placeholder only");
    return ESP_ERR_NOT_SUPPORTED;
}

