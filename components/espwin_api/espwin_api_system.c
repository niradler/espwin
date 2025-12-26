#include "espwin_api.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <stdarg.h>

static const char *TAG = "espwin_api";

void espwin_system_exit(void) {
}

void espwin_system_delay_ms(uint32_t ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}

uint32_t espwin_system_get_time_ms(void) {
    return esp_timer_get_time() / 1000;
}

void espwin_system_log(const char *format, ...) {
    va_list args;
    va_start(args, format);
    esp_log_writev(ESP_LOG_INFO, TAG, format, args);
    va_end(args);
}

