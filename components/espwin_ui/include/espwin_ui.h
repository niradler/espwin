#pragma once

#include "esp_err.h"
#include "espwin_ui_modal.h"
#include "espwin_ui_fileview.h"
#include "espwin_ui_theme.h"
#include "espwin_ui_os_manager.h"
#include "espwin_ui_home.h"
#include "espwin_ui_window_manager.h"
#include "espwin_ui_footer_nav.h"
#include "espwin_ui_touch_manager.h"
#include "espwin_app_file_explorer.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize the UI system (OS manager, persistent footer, etc.)
 */
esp_err_t espwin_ui_init(void);

/**
 * Show splash screen
 */
void espwin_ui_show_splash(const char *title, const char *version);

#ifdef __cplusplus
}
#endif

