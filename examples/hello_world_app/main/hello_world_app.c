#include "espwin_api.h"
#include <stdbool.h>

static bool should_exit = false;

static void back_button_clicked(lv_event_t *e) {
    should_exit = true;
}

void app_main(void) {
    espwin_system_log("Hello World App starting!");
    
    lv_obj_t *screen = espwin_display_get_screen();
    espwin_display_clear(0x2C2C2C);
    
    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "Hello ESPWin!");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -40);
    
    lv_obj_t *msg = lv_label_create(screen);
    lv_label_set_text(msg, "This is a demo ELF app\nrunning on ESPWin OS!");
    lv_obj_set_style_text_color(msg, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_align(msg, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(msg, LV_ALIGN_CENTER, 0, 10);
    
    lv_obj_t *btn = lv_btn_create(screen);
    lv_obj_set_size(btn, 120, 50);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -30);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x4CAF50), 0);
    
    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "Exit");
    lv_obj_center(btn_label);
    
    lv_obj_add_event_cb(btn, back_button_clicked, LV_EVENT_CLICKED, NULL);
    
    while (!should_exit) {
        espwin_system_delay_ms(100);
    }
    
    espwin_system_log("Hello World App exiting");
    espwin_system_exit();
}

