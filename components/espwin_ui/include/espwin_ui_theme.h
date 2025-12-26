#pragma once

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ESPWIN_COLOR_BG              lv_color_hex(0x000000)
#define ESPWIN_COLOR_BG_SECONDARY    lv_color_hex(0x1A1A1A)
#define ESPWIN_COLOR_BG_TERTIARY     lv_color_hex(0x2A2A2A)

#define ESPWIN_COLOR_PRIMARY         lv_color_hex(0xFF8C00)
#define ESPWIN_COLOR_PRIMARY_LIGHT   lv_color_hex(0xFFAA33)
#define ESPWIN_COLOR_PRIMARY_DARK    lv_color_hex(0xCC7000)

#define ESPWIN_COLOR_SECONDARY       lv_color_hex(0x444444)
#define ESPWIN_COLOR_SECONDARY_LIGHT lv_color_hex(0x666666)
#define ESPWIN_COLOR_SECONDARY_DARK  lv_color_hex(0x333333)

#define ESPWIN_COLOR_SUCCESS         lv_color_hex(0x00CC00)
#define ESPWIN_COLOR_WARNING         lv_color_hex(0xFFAA00)
#define ESPWIN_COLOR_ERROR           lv_color_hex(0xFF0000)
#define ESPWIN_COLOR_INFO            lv_color_hex(0x0088FF)

#define ESPWIN_COLOR_TEXT            lv_color_hex(0xFFFFFF)
#define ESPWIN_COLOR_TEXT_SECONDARY  lv_color_hex(0xAAAAAA)
#define ESPWIN_COLOR_TEXT_DARK       lv_color_hex(0x000000)

#define ESPWIN_COLOR_BORDER          lv_color_hex(0x444444)
#define ESPWIN_COLOR_BORDER_LIGHT    lv_color_hex(0x666666)

#ifdef __cplusplus
}
#endif

