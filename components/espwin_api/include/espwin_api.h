#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

void espwin_display_clear(uint32_t color);
void espwin_display_draw_pixel(int x, int y, uint32_t color);
void espwin_display_draw_rect(int x, int y, int w, int h, uint32_t color);
void espwin_display_draw_text(int x, int y, const char *text, uint32_t color);
lv_obj_t* espwin_display_get_screen(void);

void espwin_system_exit(void);
void espwin_system_delay_ms(uint32_t ms);
uint32_t espwin_system_get_time_ms(void);
void espwin_system_log(const char *format, ...);

#ifdef __cplusplus
}
#endif

