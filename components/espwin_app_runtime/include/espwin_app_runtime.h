#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t espwin_app_runtime_init(void);
esp_err_t espwin_app_load_and_run(const char *app_path);

#ifdef __cplusplus
}
#endif

