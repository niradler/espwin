#include "espwin_ui_modal.h"
#include "espwin_ui_theme.h"
#include "espwin_bsp.h"
#include "esp_log.h"

static const char *TAG = "ui_modal";
static lv_obj_t *modal_container = NULL;
static espwin_ui_modal_callback_t ok_callback = NULL;

static void ok_button_clicked(lv_event_t *e) {
    ESP_LOGI(TAG, "OK button clicked");
    espwin_ui_modal_callback_t callback = ok_callback;
    ok_callback = NULL;
    if (modal_container != NULL) {
        lv_obj_del(modal_container);
        modal_container = NULL;
        lv_timer_handler();
    }
    if (callback) {
        callback();
    }
}

esp_err_t espwin_ui_modal_show(const char *title, const char *message, espwin_ui_modal_callback_t on_ok) {
    if (modal_container != NULL) {
        espwin_ui_modal_close();
    }
    
    ok_callback = on_ok;
    
    modal_container = lv_obj_create(lv_scr_act());
    lv_obj_set_size(modal_container, ESPWIN_DISPLAY_WIDTH, ESPWIN_DISPLAY_HEIGHT);
    lv_obj_set_style_bg_color(modal_container, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(modal_container, LV_OPA_90, 0);
    lv_obj_set_style_border_width(modal_container, 0, 0);
    lv_obj_set_style_radius(modal_container, 0, 0);
    lv_obj_center(modal_container);
    
    lv_obj_t *modal_box = lv_obj_create(modal_container);
    lv_obj_set_size(modal_box, 260, 160);
    lv_obj_center(modal_box);
    lv_obj_set_style_bg_color(modal_box, lv_color_hex(0x000000), 0);
    lv_obj_set_style_border_color(modal_box, lv_color_hex(0xFF8C00), 0);
    lv_obj_set_style_border_width(modal_box, 2, 0);
    lv_obj_set_style_radius(modal_box, 8, 0);
    lv_obj_set_style_pad_all(modal_box, 15, 0);
    
    lv_obj_t *title_label = lv_label_create(modal_box);
    lv_label_set_text(title_label, title);
    lv_obj_set_style_text_color(title_label, lv_color_hex(0xFF8C00), 0);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 0);
    
    lv_obj_t *msg_label = lv_label_create(modal_box);
    lv_label_set_text(msg_label, message);
    lv_obj_set_style_text_color(msg_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_align(msg_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(msg_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(msg_label, 220);
    lv_obj_align(msg_label, LV_ALIGN_CENTER, 0, -10);
    
    lv_obj_t *ok_btn = lv_btn_create(modal_box);
    lv_obj_set_size(ok_btn, 100, 40);
    lv_obj_align(ok_btn, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(ok_btn, lv_color_hex(0xFF8C00), 0);
    lv_obj_set_style_bg_color(ok_btn, lv_color_hex(0xFFAA33), LV_STATE_PRESSED);
    lv_obj_set_style_radius(ok_btn, 6, 0);
    lv_obj_set_style_shadow_width(ok_btn, 0, 0);
    lv_obj_add_event_cb(ok_btn, ok_button_clicked, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *ok_label = lv_label_create(ok_btn);
    lv_label_set_text(ok_label, "OK");
    lv_obj_set_style_text_color(ok_label, lv_color_hex(0x000000), 0);
    lv_obj_center(ok_label);
    
    lv_timer_handler();
    
    ESP_LOGI(TAG, "Modal shown: %s", title);
    return ESP_OK;
}

void espwin_ui_modal_close(void) {
    if (modal_container != NULL) {
        lv_obj_del(modal_container);
        modal_container = NULL;
        ok_callback = NULL;
        lv_timer_handler();
    }
}

