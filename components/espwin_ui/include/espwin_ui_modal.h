#pragma once

#include "lvgl.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*espwin_ui_modal_callback_t)(void);

typedef enum {
    MODAL_TYPE_INFO,
    MODAL_TYPE_WARNING,
    MODAL_TYPE_DANGER
} espwin_modal_type_t;

typedef enum {
    MODAL_BTN_OK,
    MODAL_BTN_OK_CANCEL,
    MODAL_BTN_YES_NO
} espwin_modal_buttons_t;

esp_err_t espwin_ui_modal_show(const char *title, const char *message, espwin_ui_modal_callback_t on_ok);

esp_err_t espwin_modal_show_ex(
    espwin_modal_type_t type,
    const char *title,
    const char *message,
    espwin_modal_buttons_t buttons,
    espwin_ui_modal_callback_t on_ok,
    espwin_ui_modal_callback_t on_cancel
);

void espwin_ui_modal_close(void);

#ifdef __cplusplus
}
#endif

