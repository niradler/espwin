#include "espwin_ui.h"
#include "espwin_display.h"
#include "espwin_ui_theme.h"
#include "lvgl.h"
#include "esp_log.h"

static const char *TAG = "espwin_ui";

void espwin_ui_show_splash(const char *title, const char *version) {
    ESP_LOGI(TAG, "Showing splash screen");
    
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x000000), 0);
    
    lv_obj_t *title_label = lv_label_create(scr);
    lv_label_set_text(title_label, title);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(title_label, lv_color_hex(0xFF8C00), 0);
    lv_obj_align(title_label, LV_ALIGN_CENTER, 0, -20);
    
    lv_obj_t *version_label = lv_label_create(scr);
    lv_label_set_text_fmt(version_label, "v%s", version);
    lv_obj_set_style_text_color(version_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(version_label, LV_ALIGN_CENTER, 0, 10);
    
    lv_timer_handler();
}

void espwin_ui_show_welcome(void) {
    espwin_ui_modal_show(
        "WELCOME TO ESPWIN",
        "Navigate files and load ELF apps.\n\nPress OK to continue.",
        espwin_ui_file_explorer_start
    );
}


