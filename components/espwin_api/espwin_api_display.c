#include "espwin_api.h"
#include "espwin_display.h"

void espwin_display_clear(uint32_t color) {
    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_hex(color), 0);
}

void espwin_display_draw_pixel(int x, int y, uint32_t color) {
}

void espwin_display_draw_rect(int x, int y, int w, int h, uint32_t color) {
    lv_obj_t *rect = lv_obj_create(lv_scr_act());
    lv_obj_set_size(rect, w, h);
    lv_obj_set_pos(rect, x, y);
    lv_obj_set_style_bg_color(rect, lv_color_hex(color), 0);
    lv_obj_set_style_border_width(rect, 0, 0);
}

void espwin_display_draw_text(int x, int y, const char *text, uint32_t color) {
    lv_obj_t *label = lv_label_create(lv_scr_act());
    lv_label_set_text(label, text);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
}

lv_obj_t* espwin_display_get_screen(void) {
    return lv_scr_act();
}

