#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ESPWIN_SD_MOUNT_POINT "/sdcard"

esp_err_t espwin_sdcard_mount(void);
esp_err_t espwin_sdcard_unmount(void);
void espwin_sdcard_setup_dirs(void);

#ifdef __cplusplus
}
#endif

