#include "espwin_ui_os_manager.h"
#include "espwin_ui_touch_manager.h"
#include "espwin_ui_window_manager.h"
#include "espwin_ui_footer_nav.h"
#include "espwin_ui_home.h"
#include "espwin_ui_debug.h"
#include "esp_log.h"

static const char *TAG = "os_manager";

typedef struct {
    espwin_app_info_t apps[ESPWIN_OS_MAX_APPS];
    uint8_t app_count;
    int8_t current_app_id;
} espwin_os_state_t;

static espwin_os_state_t os_state = {
    .app_count = 0,
    .current_app_id = -1
};

esp_err_t espwin_os_manager_init(void) {
    ESP_LOGI(TAG, "Initializing OS Manager");
    
    esp_err_t ret = espwin_touch_manager_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize touch manager");
        return ret;
    }
    
    os_state.app_count = 0;
    os_state.current_app_id = -1;
    
    ESP_LOGI(TAG, "OS Manager initialized");
    return ESP_OK;
}

esp_err_t espwin_os_register_app(const espwin_app_info_t *app_info) {
    if (app_info == NULL) {
        ESP_LOGE(TAG, "App info is NULL");
        return ESP_ERR_INVALID_ARG;
    }
    
    if (os_state.app_count >= ESPWIN_OS_MAX_APPS) {
        ESP_LOGE(TAG, "Maximum number of apps reached");
        return ESP_ERR_NO_MEM;
    }
    
    espwin_app_info_t *app = &os_state.apps[os_state.app_count];
    
    strncpy(app->name, app_info->name, sizeof(app->name) - 1);
    app->name[sizeof(app->name) - 1] = '\0';
    app->icon = app_info->icon;
    app->launch_cb = app_info->launch_cb;
    app->close_cb = app_info->close_cb;
    app->flags = app_info->flags;
    
    ESP_LOGI(TAG, "Registered app #%d: %s", os_state.app_count, app->name);
    os_state.app_count++;
    
    return ESP_OK;
}

void espwin_os_show_home(void) {
    ESP_LOGI(TAG, "Showing home screen");
    
    // Close current app WITHOUT calling close callback (prevent recursion)
    if (os_state.current_app_id >= 0) {
        ESP_LOGI(TAG, "Closing current app (ID: %d)", os_state.current_app_id);
        os_state.current_app_id = -1;
    }
    
    espwin_window_close();
    // Footer is persistent, just clear callback
    espwin_footer_nav_set_callback(NULL);
    
    espwin_ui_home_show();
}

void espwin_os_launch_app(uint8_t app_id) {
    if (app_id >= os_state.app_count) {
        ESP_LOGE(TAG, "Invalid app ID: %d", app_id);
        return;
    }
    
    ESPWIN_DEBUG_LOG(TAG, "=== LAUNCHING APP: %s (ID: %d) ===", os_state.apps[app_id].name, app_id);
    ESP_LOGI(TAG, "Launching app #%d: %s", app_id, os_state.apps[app_id].name);
    
    if (os_state.current_app_id >= 0) {
        const espwin_app_info_t *prev_app = &os_state.apps[os_state.current_app_id];
        if (prev_app->close_cb) {
            prev_app->close_cb();
        }
    }
    
    os_state.current_app_id = app_id;
    
    const espwin_app_info_t *app = &os_state.apps[app_id];
    
    if (app->launch_cb) {
        app->launch_cb();
    }
}

uint8_t espwin_os_get_app_count(void) {
    return os_state.app_count;
}

const espwin_app_info_t* espwin_os_get_app_info(uint8_t app_id) {
    if (app_id >= os_state.app_count) {
        return NULL;
    }
    return &os_state.apps[app_id];
}

void espwin_os_close_current_app(void) {
    if (os_state.current_app_id >= 0) {
        ESP_LOGI(TAG, "Closing current app: %s", os_state.apps[os_state.current_app_id].name);
        espwin_os_show_home();
    }
}

