#include "espwin_ui.h"
#include "espwin_ui_os_manager.h"
#include "espwin_ui_footer_nav.h"
#include "espwin_display.h"
#include "espwin_ui_theme.h"
#include "lvgl.h"
#include "esp_log.h"

static const char *TAG = "espwin_ui";

esp_err_t espwin_ui_init(void) {
    ESP_LOGI(TAG, "Initializing ESPWin UI");
    
    // Initialize OS Manager
    ESP_ERROR_CHECK(espwin_os_manager_init());
    
    // Initialize persistent footer navigation (always visible, like Android)
    espwin_footer_nav_init();
    
    ESP_LOGI(TAG, "ESPWin UI initialization complete");
    return ESP_OK;
}

void espwin_ui_show_splash(const char *title, const char *version) {
    ESP_LOGI(TAG, "Showing splash screen");
    
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    
    lv_obj_set_style_bg_color(scr, ESPWIN_COLOR_BG, 0);
    
    lv_obj_t *title_label = lv_label_create(scr);
    lv_label_set_text(title_label, title);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(title_label, ESPWIN_COLOR_PRIMARY, 0);
    lv_obj_align(title_label, LV_ALIGN_CENTER, 0, -20);
    
    lv_obj_t *version_label = lv_label_create(scr);
    lv_label_set_text_fmt(version_label, "v%s", version);
    lv_obj_set_style_text_color(version_label, ESPWIN_COLOR_TEXT, 0);
    lv_obj_align(version_label, LV_ALIGN_CENTER, 0, 10);
    
    lv_timer_handler();
}
