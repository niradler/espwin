#include "espwin_ui_fileview.h"
#include "espwin_ui.h"
#include "espwin_ui_os_manager.h"
#include "espwin_ui_theme.h"
#include "espwin_ui_debug.h"
#include "espwin_bsp.h"
#include "lvgl.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>

static const char *TAG = "fileview";

static void close_button_clicked(lv_event_t *e) {
    ESPWIN_DEBUG_LOG(TAG, "=== BACK BUTTON PRESSED in file viewer ===");
    ESP_LOGI(TAG, "Closing file viewer, returning to home");
    espwin_os_show_home();
}

esp_err_t espwin_ui_fileview_show(const char *filepath) {
    ESP_LOGI(TAG, "Showing file: %s", filepath);
    
    FILE *file = fopen(filepath, "r");
    if (file == NULL) {
        ESP_LOGE(TAG, "Failed to open file");
        return ESP_FAIL;
    }
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    if (size > 4096) size = 4096;
    
    char *content = malloc(size + 1);
    if (content == NULL) {
        fclose(file);
        return ESP_ERR_NO_MEM;
    }
    
    fread(content, 1, size, file);
    content[size] = '\0';
    fclose(file);
    
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    lv_obj_set_style_bg_color(scr, ESPWIN_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    
    lv_obj_t *header = lv_obj_create(scr);
    lv_obj_set_size(header, ESPWIN_DISPLAY_WIDTH, 40);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(header, ESPWIN_COLOR_BG_SECONDARY, 0);
    lv_obj_set_style_bg_opa(header, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_pad_all(header, 0, 0);
    
    const char *filename = strrchr(filepath, '/');
    filename = filename ? filename + 1 : filepath;
    
    lv_obj_t *title = lv_label_create(header);
    lv_label_set_text(title, filename);
    lv_obj_set_style_text_color(title, ESPWIN_COLOR_TEXT, 0);
    lv_obj_align(title, LV_ALIGN_LEFT_MID, 10, 0);
    
    lv_obj_t *close_btn = lv_btn_create(header);
    lv_obj_set_size(close_btn, 50, 30);
    lv_obj_align(close_btn, LV_ALIGN_RIGHT_MID, -5, 0);
    lv_obj_set_style_bg_color(close_btn, ESPWIN_COLOR_PRIMARY, 0);
    lv_obj_set_style_bg_opa(close_btn, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(close_btn, ESPWIN_COLOR_PRIMARY_LIGHT, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(close_btn, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_radius(close_btn, 4, 0);
    lv_obj_set_style_shadow_width(close_btn, 0, 0);
    lv_obj_add_event_cb(close_btn, close_button_clicked, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *close_label = lv_label_create(close_btn);
    lv_label_set_text(close_label, "BACK");
    lv_obj_set_style_text_color(close_label, ESPWIN_COLOR_TEXT_DARK, 0);
    lv_obj_center(close_label);
    
    lv_obj_t *text_area = lv_textarea_create(scr);
    lv_obj_set_size(text_area, ESPWIN_DISPLAY_WIDTH - 10, ESPWIN_DISPLAY_HEIGHT - 50);
    lv_obj_align(text_area, LV_ALIGN_TOP_MID, 0, 45);
    lv_textarea_set_text(text_area, content);
    lv_obj_set_style_bg_color(text_area, ESPWIN_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(text_area, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(text_area, ESPWIN_COLOR_TEXT, 0);
    lv_obj_set_style_border_width(text_area, 0, 0);
    
    free(content);
    lv_timer_handler();
    
    return ESP_OK;
}

