#pragma once

#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ESPWIN_OS_MAX_APPS 16

typedef void (*espwin_app_launch_cb_t)(void);
typedef void (*espwin_app_close_cb_t)(void);

typedef enum {
    ESPWIN_APP_FLAG_FULLSCREEN = (1 << 0),
    ESPWIN_APP_FLAG_NO_FOOTER = (1 << 1),
    ESPWIN_APP_FLAG_NO_CLOSE_BTN = (1 << 2)
} espwin_app_flags_t;

typedef struct {
    char name[32];
    const lv_img_dsc_t *icon;
    espwin_app_launch_cb_t launch_cb;
    espwin_app_close_cb_t close_cb;
    uint32_t flags;
} espwin_app_info_t;

esp_err_t espwin_os_manager_init(void);
esp_err_t espwin_os_register_app(const espwin_app_info_t *app_info);
void espwin_os_show_home(void);
void espwin_os_launch_app(uint8_t app_id);
uint8_t espwin_os_get_app_count(void);
const espwin_app_info_t* espwin_os_get_app_info(uint8_t app_id);
void espwin_os_close_current_app(void);

#ifdef __cplusplus
}
#endif

