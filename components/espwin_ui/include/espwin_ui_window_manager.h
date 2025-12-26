#pragma once

#include "esp_err.h"
#include "lvgl.h"
#include "espwin_ui_os_manager.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    WINDOW_MODE_WINDOWED,
    WINDOW_MODE_FULLSCREEN
} espwin_window_mode_t;

lv_obj_t* espwin_window_create(const char *title, espwin_window_mode_t mode, bool show_footer);
void espwin_window_close(void);
void espwin_window_set_close_cb(espwin_app_close_cb_t callback);
lv_obj_t* espwin_window_get_content_area(void);
bool espwin_window_is_active(void);

#ifdef __cplusplus
}
#endif

