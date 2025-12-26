#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_system.h"
#include "nvs_flash.h"

#include "espwin_init.h"
#include "espwin_bsp.h"
#include "espwin_display.h"
#include "espwin_touch.h"
#include "espwin_sdcard.h"
#include "espwin_ui.h"
#include "espwin_app_runtime.h"

static const char *TAG = "ESPWIN";

void app_main(void) {
    ESP_LOGI(TAG, "ESPWin v0.1.0 starting...");

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(espwin_bsp_init());

    ESP_ERROR_CHECK(espwin_display_init());
    
    ESP_ERROR_CHECK(espwin_touch_init());

    espwin_ui_show_splash("ESPWin", "0.1.0");
    vTaskDelay(pdMS_TO_TICKS(2000));

    ret = espwin_sdcard_mount();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "SD card mount failed, continuing without SD");
    } else {
        espwin_sdcard_setup_dirs();
    }

    ESP_ERROR_CHECK(espwin_app_runtime_init());

    // Initialize UI system (includes OS manager and persistent footer)
    ESP_ERROR_CHECK(espwin_ui_init());
    
    espwin_app_file_explorer_init();
    
    espwin_os_show_home();

    ESP_LOGI(TAG, "ESPWin initialization complete");
    
    while (1) {
        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

