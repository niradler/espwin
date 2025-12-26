#pragma once

#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t espwin_display_init(void);
lv_disp_t* espwin_display_get(void);
void espwin_display_set_brightness(uint8_t brightness);

#ifdef __cplusplus
}
#endif

