#pragma once

#include "esp_err.h"
#include "espwin_ui_modal.h"
#include "espwin_ui_fileview.h"
#include "espwin_ui_theme.h"

#ifdef __cplusplus
extern "C" {
#endif

void espwin_ui_show_splash(const char *title, const char *version);
void espwin_ui_show_welcome(void);
void espwin_ui_file_explorer_start(void);

#ifdef __cplusplus
}
#endif

