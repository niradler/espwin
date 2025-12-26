#include "espwin_ui_footer_nav.h"
#include "espwin_bsp.h"
#include "espwin_ui_theme.h"
#include "espwin_ui_debug.h"
#include "esp_log.h"

static const char *TAG = "footer_nav";

#define FOOTER_HEIGHT 40
#define NAV_BTN_WIDTH 53
#define NAV_BTN_HEIGHT 35

typedef struct {
    lv_obj_t *footer_container;
    lv_obj_t *nav_buttons[6];
    espwin_nav_callback_t callback;
    uint32_t button_mask;
    bool initialized;
} footer_nav_state_t;

static footer_nav_state_t nav_state = {0};

static const char *btn_labels[] = {
    "BACK",
    "UP",
    "DOWN",
    "LEFT",
    "RIGHT",
    "OK"
};

static void nav_btn_clicked(lv_event_t *e) {
    espwin_nav_btn_t btn_type = (espwin_nav_btn_t)(intptr_t)lv_event_get_user_data(e);
    
    ESPWIN_DEBUG_LOG(TAG, "=== NAV BUTTON PRESSED: %s ===", btn_labels[btn_type]);
    ESP_LOGI(TAG, "Nav button clicked: %s", btn_labels[btn_type]);
    
    if (nav_state.callback) {
        nav_state.callback(btn_type);
    }
}

static void rebuild_buttons(void) {
    if (!nav_state.footer_container) return;
    
    // Clear existing buttons
    for (int i = 0; i < 6; i++) {
        if (nav_state.nav_buttons[i]) {
            lv_obj_del(nav_state.nav_buttons[i]);
            nav_state.nav_buttons[i] = NULL;
        }
    }
    
    // Create buttons based on mask
    int total_buttons = 6;
    int spacing = 1;
    int x_pos = spacing;
    
    for (int i = 0; i < total_buttons; i++) {
        if (!(nav_state.button_mask & (1 << i))) {
            continue;
        }
        
        lv_obj_t *btn = lv_btn_create(nav_state.footer_container);
        lv_obj_set_size(btn, NAV_BTN_WIDTH, NAV_BTN_HEIGHT);
        lv_obj_set_pos(btn, x_pos, 2);
        
        // Apply our custom styles (override default theme)
        lv_obj_set_style_bg_color(btn, ESPWIN_COLOR_BG_TERTIARY, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(btn, ESPWIN_COLOR_PRIMARY, LV_STATE_PRESSED);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_STATE_PRESSED);
        lv_obj_set_style_radius(btn, 4, 0);
        lv_obj_set_style_shadow_width(btn, 0, 0);
        lv_obj_set_style_border_width(btn, 1, 0);
        lv_obj_set_style_border_color(btn, ESPWIN_COLOR_BORDER, 0);
        lv_obj_set_style_border_opa(btn, LV_OPA_COVER, 0);
        lv_obj_set_style_pad_all(btn, 4, 0);
        lv_obj_set_style_pad_left(btn, 6, 0);
        lv_obj_set_style_pad_right(btn, 6, 0);
        
        lv_obj_add_event_cb(btn, nav_btn_clicked, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        
        lv_obj_t *label = lv_label_create(btn);
        lv_label_set_text(label, btn_labels[i]);
        lv_obj_set_style_text_color(label, ESPWIN_COLOR_TEXT, 0);
        lv_obj_set_style_text_opa(label, LV_OPA_COVER, 0);
        lv_obj_center(label);
        
        nav_state.nav_buttons[i] = btn;
        x_pos += NAV_BTN_WIDTH + spacing;
    }
}

void espwin_footer_nav_init(void) {
    if (nav_state.initialized) {
        ESP_LOGW(TAG, "Footer already initialized");
        return;
    }
    
    ESP_LOGI(TAG, "Initializing persistent footer navigation");
    
    nav_state.button_mask = NAV_BTN_MASK_ALL;
    
    // Use system layer - this is the most persistent layer above everything
    lv_obj_t *layer_sys = lv_layer_sys();
    if (layer_sys == NULL) {
        ESP_LOGE(TAG, "Failed to get system layer!");
        return;
    }
    
    ESP_LOGI(TAG, "Creating footer on system layer");
    
    nav_state.footer_container = lv_obj_create(layer_sys);
    if (nav_state.footer_container == NULL) {
        ESP_LOGE(TAG, "Failed to create footer container!");
        return;
    }
    
    lv_obj_set_size(nav_state.footer_container, ESPWIN_DISPLAY_WIDTH, FOOTER_HEIGHT);
    lv_obj_align(nav_state.footer_container, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(nav_state.footer_container, ESPWIN_COLOR_BG_SECONDARY, 0);
    lv_obj_set_style_bg_opa(nav_state.footer_container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(nav_state.footer_container, 1, 0);
    lv_obj_set_style_border_color(nav_state.footer_container, ESPWIN_COLOR_PRIMARY, 0);
    lv_obj_set_style_border_side(nav_state.footer_container, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_radius(nav_state.footer_container, 0, 0);
    lv_obj_set_style_pad_all(nav_state.footer_container, 2, 0);
    
    // Make it un-deletable and always on top
    lv_obj_add_flag(nav_state.footer_container, LV_OBJ_FLAG_FLOATING);
    lv_obj_clear_flag(nav_state.footer_container, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(nav_state.footer_container, LV_OBJ_FLAG_CLICKABLE);
    
    ESP_LOGI(TAG, "Footer container created, building buttons");
    
    rebuild_buttons();
    
    nav_state.initialized = true;
    ESP_LOGI(TAG, "Persistent footer navigation initialized on system layer");
    
    lv_timer_handler();
}

void espwin_footer_nav_set_callback(espwin_nav_callback_t callback) {
    ESPWIN_DEBUG_LOG(TAG, "Setting footer callback");
    nav_state.callback = callback;
}

void espwin_footer_nav_set_buttons(uint32_t button_mask) {
    ESPWIN_DEBUG_LOG(TAG, "Setting button mask: 0x%02X", button_mask);
    nav_state.button_mask = button_mask;
    rebuild_buttons();
}

int espwin_footer_nav_get_height(void) {
    return FOOTER_HEIGHT;
}

