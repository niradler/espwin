#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define ESPWIN_DEBUG_ENABLED 1

#if ESPWIN_DEBUG_ENABLED
    #define ESPWIN_DEBUG_LOG(tag, format, ...) ESP_LOGI(tag, format, ##__VA_ARGS__)
#else
    #define ESPWIN_DEBUG_LOG(tag, format, ...) do {} while(0)
#endif

#ifdef __cplusplus
}
#endif

