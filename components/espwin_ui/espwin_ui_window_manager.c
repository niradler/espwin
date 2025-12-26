#include "espwin_ui_window_manager.h"
#include "espwin_bsp.h"
#include "espwin_ui_theme.h"
#include "esp_log.h"

static const char *TAG = "window_manager";

#define TITLE_BAR_HEIGHT 30
#define CLOSE_BTN_SIZE 24

typedef struct {
    lv_obj_t *window_container;
    lv_obj_t *title_bar;
    lv_obj_t *content_area;
    lv_obj_t *close_btn;
    espwin_window_mode_t mode;
    espwin_app_close_cb_t close_callback;
} window_state_t;

static window_state_t window_state = {0};

static void close_btn_clicked(lv_event_t *e) {
    ESP_LOGI(TAG, "Close button clicked");
    
    if (window_state.close_callback) {
        window_state.close_callback();
    }
}

lv_obj_t* espwin_window_create(const char *title, espwin_window_mode_t mode, bool show_footer) {
    ESP_LOGI(TAG, "Creating window: %s (mode=%d, footer=%d)", title, mode, show_footer);
    
    if (window_state.window_container != NULL) {
        espwin_window_close();
    }
    
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    
    window_state.mode = mode;
    window_state.close_callback = NULL;
    
    int footer_height = show_footer ? 40 : 0;
    int content_y_start = 0;
    int content_height = ESPWIN_DISPLAY_HEIGHT - footer_height;
    
    if (mode == WINDOW_MODE_WINDOWED) {
        window_state.title_bar = lv_obj_create(scr);
        lv_obj_set_size(window_state.title_bar, ESPWIN_DISPLAY_WIDTH, TITLE_BAR_HEIGHT);
        lv_obj_align(window_state.title_bar, LV_ALIGN_TOP_MID, 0, 0);
        lv_obj_set_style_bg_color(window_state.title_bar, ESPWIN_COLOR_PRIMARY, 0);
        lv_obj_set_style_border_width(window_state.title_bar, 0, 0);
        lv_obj_set_style_radius(window_state.title_bar, 0, 0);
        lv_obj_set_style_pad_all(window_state.title_bar, 5, 0);
        
        lv_obj_t *title_label = lv_label_create(window_state.title_bar);
        lv_label_set_text(title_label, title);
        lv_obj_set_style_text_color(title_label, ESPWIN_COLOR_TEXT_DARK, 0);
        lv_obj_align(title_label, LV_ALIGN_LEFT_MID, 5, 0);
        
        window_state.close_btn = lv_btn_create(window_state.title_bar);
        lv_obj_set_size(window_state.close_btn, CLOSE_BTN_SIZE, CLOSE_BTN_SIZE);
        lv_obj_align(window_state.close_btn, LV_ALIGN_RIGHT_MID, -3, 0);
        lv_obj_set_style_bg_color(window_state.close_btn, ESPWIN_COLOR_TEXT_DARK, 0);
        lv_obj_set_style_bg_color(window_state.close_btn, ESPWIN_COLOR_SECONDARY_DARK, LV_STATE_PRESSED);
        lv_obj_set_style_radius(window_state.close_btn, 3, 0);
        lv_obj_set_style_shadow_width(window_state.close_btn, 0, 0);
        lv_obj_add_event_cb(window_state.close_btn, close_btn_clicked, LV_EVENT_CLICKED, NULL);
        
        lv_obj_t *close_label = lv_label_create(window_state.close_btn);
        lv_label_set_text(close_label, "X");
        lv_obj_set_style_text_color(close_label, ESPWIN_COLOR_TEXT, 0);
        lv_obj_center(close_label);
        
        content_y_start = TITLE_BAR_HEIGHT;
        content_height -= TITLE_BAR_HEIGHT;
    } else {
        window_state.close_btn = lv_btn_create(scr);
        lv_obj_set_size(window_state.close_btn, CLOSE_BTN_SIZE, CLOSE_BTN_SIZE);
        lv_obj_align(window_state.close_btn, LV_ALIGN_TOP_RIGHT, -5, 5);
        lv_obj_set_style_bg_color(window_state.close_btn, ESPWIN_COLOR_PRIMARY, 0);
        lv_obj_set_style_bg_opa(window_state.close_btn, LV_OPA_80, 0);
        lv_obj_set_style_radius(window_state.close_btn, 12, 0);
        lv_obj_set_style_shadow_width(window_state.close_btn, 0, 0);
        lv_obj_add_event_cb(window_state.close_btn, close_btn_clicked, LV_EVENT_CLICKED, NULL);
        
        lv_obj_t *close_label = lv_label_create(window_state.close_btn);
        lv_label_set_text(close_label, "X");
        lv_obj_set_style_text_color(close_label, ESPWIN_COLOR_TEXT_DARK, 0);
        lv_obj_center(close_label);
    }
    
    window_state.content_area = lv_obj_create(scr);
    lv_obj_set_size(window_state.content_area, ESPWIN_DISPLAY_WIDTH, content_height);
    lv_obj_set_pos(window_state.content_area, 0, content_y_start);
    lv_obj_set_style_bg_color(window_state.content_area, ESPWIN_COLOR_BG, 0);
    lv_obj_set_style_border_width(window_state.content_area, 0, 0);
    lv_obj_set_style_radius(window_state.content_area, 0, 0);
    lv_obj_set_style_pad_all(window_state.content_area, 0, 0);
    
    window_state.window_container = scr;
    
    ESP_LOGI(TAG, "Window created: content area (%dx%d at y=%d)", 
             ESPWIN_DISPLAY_WIDTH, content_height, content_y_start);
    
    return window_state.content_area;
}

void espwin_window_close(void) {
    ESP_LOGI(TAG, "Closing window");
    
    if (window_state.window_container != NULL) {
        window_state.window_container = NULL;
        window_state.title_bar = NULL;
        window_state.content_area = NULL;
        window_state.close_btn = NULL;
        window_state.close_callback = NULL;
    }
}

void espwin_window_set_close_cb(espwin_app_close_cb_t callback) {
    window_state.close_callback = callback;
}

lv_obj_t* espwin_window_get_content_area(void) {
    return window_state.content_area;
}

bool espwin_window_is_active(void) {
    return window_state.window_container != NULL;
}

