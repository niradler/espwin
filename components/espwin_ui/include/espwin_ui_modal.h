#pragma once

#include "lvgl.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*espwin_ui_modal_callback_t)(void);

esp_err_t espwin_ui_modal_show(const char *title, const char *message, espwin_ui_modal_callback_t on_ok);
void espwin_ui_modal_close(void);

#ifdef __cplusplus
}
#endif

