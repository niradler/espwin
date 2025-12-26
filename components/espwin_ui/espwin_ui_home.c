#include "espwin_ui_home.h"
#include "espwin_ui_os_manager.h"
#include "espwin_bsp.h"
#include "espwin_ui_theme.h"
#include "espwin_ui_debug.h"
#include "esp_log.h"

static const char *TAG = "home_screen";

#define TILE_WIDTH 100
#define TILE_HEIGHT 90
#define TILE_SPACING 6
#define HOME_FOOTER_HEIGHT 40

static lv_obj_t *home_container = NULL;

static void app_tile_clicked(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    uint8_t app_id = (uint8_t)(intptr_t)lv_event_get_user_data(e);
    const espwin_app_info_t *app = espwin_os_get_app_info(app_id);
    
    ESPWIN_DEBUG_LOG(TAG, "=== EVENT: %d on tile %s (ID: %d) ===", code, app ? app->name : "Unknown", app_id);
    
    if (code == LV_EVENT_CLICKED || code == LV_EVENT_SHORT_CLICKED) {
        ESPWIN_DEBUG_LOG(TAG, "=== TILE PRESSED: %s (ID: %d) ===", app ? app->name : "Unknown", app_id);
        ESP_LOGI(TAG, "App tile clicked: %d", app_id);
        espwin_os_launch_app(app_id);
    }
}

void espwin_ui_home_show(void) {
    ESP_LOGI(TAG, "Showing home screen");
    
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    
    lv_obj_set_style_bg_color(scr, ESPWIN_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    
    ESPWIN_DEBUG_LOG(TAG, "Screen size: %dx%d", ESPWIN_DISPLAY_WIDTH, ESPWIN_DISPLAY_HEIGHT);
    
    home_container = lv_obj_create(scr);
    lv_obj_set_size(home_container, ESPWIN_DISPLAY_WIDTH, ESPWIN_DISPLAY_HEIGHT - HOME_FOOTER_HEIGHT);
    lv_obj_align(home_container, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(home_container, ESPWIN_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(home_container, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(home_container, 0, 0);
    lv_obj_set_style_radius(home_container, 0, 0);
    lv_obj_set_style_pad_all(home_container, 20, 0);
    lv_obj_set_flex_flow(home_container, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(home_container, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_gap(home_container, TILE_SPACING, 0);
    
    lv_coord_t cont_x = lv_obj_get_x(home_container);
    lv_coord_t cont_y = lv_obj_get_y(home_container);
    ESPWIN_DEBUG_LOG(TAG, "Container positioned at (%d, %d) size (%dx%d)", 
                     cont_x, cont_y, ESPWIN_DISPLAY_WIDTH, ESPWIN_DISPLAY_HEIGHT - HOME_FOOTER_HEIGHT);
    
    uint8_t app_count = espwin_os_get_app_count();
    ESPWIN_DEBUG_LOG(TAG, "Displaying %d apps", app_count);
    ESP_LOGI(TAG, "Displaying %d apps", app_count);
    
    for (uint8_t i = 0; i < app_count; i++) {
        const espwin_app_info_t *app = espwin_os_get_app_info(i);
        if (app == NULL) continue;
        
        lv_obj_t *tile = lv_btn_create(home_container);
        lv_obj_set_size(tile, TILE_WIDTH, TILE_HEIGHT);
        lv_obj_set_style_bg_color(tile, ESPWIN_COLOR_BG_SECONDARY, 0);
        lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(tile, ESPWIN_COLOR_PRIMARY, LV_STATE_PRESSED);
        lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, LV_STATE_PRESSED);
        lv_obj_set_style_radius(tile, 8, 0);
        lv_obj_set_style_shadow_width(tile, 0, 0);
        lv_obj_set_style_border_width(tile, 2, 0);
        lv_obj_set_style_border_color(tile, ESPWIN_COLOR_BORDER, 0);
        
        // Add multiple event types to catch ANY interaction
        lv_obj_add_event_cb(tile, app_tile_clicked, LV_EVENT_CLICKED, (void*)(intptr_t)i);
        lv_obj_add_event_cb(tile, app_tile_clicked, LV_EVENT_PRESSED, (void*)(intptr_t)i);
        lv_obj_add_event_cb(tile, app_tile_clicked, LV_EVENT_SHORT_CLICKED, (void*)(intptr_t)i);
        
        // Make sure it's clickable
        lv_obj_clear_flag(tile, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(tile, LV_OBJ_FLAG_CLICKABLE);
        
        lv_obj_set_flex_flow(tile, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(tile, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_all(tile, 8, 0);
        
        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(10));
        
        lv_coord_t x = lv_obj_get_x(tile);
        lv_coord_t y = lv_obj_get_y(tile);
        lv_coord_t w = lv_obj_get_width(tile);
        lv_coord_t h = lv_obj_get_height(tile);
        ESPWIN_DEBUG_LOG(TAG, "Tile %d '%s' at (%d,%d) size %dx%d, clickable area: (%d,%d) to (%d,%d)", 
                         i, app->name, x, y, w, h, x, y, x+w, y+h);
        ESP_LOGI(TAG, "Tile %d (%s) positioned at (%d, %d) size (%d x %d)", 
                 i, app->name, x, y, w, h);
        
        if (app->icon != NULL) {
            lv_obj_t *icon = lv_img_create(tile);
            lv_img_set_src(icon, app->icon);
        } else {
            lv_obj_t *icon_placeholder = lv_obj_create(tile);
            lv_obj_set_size(icon_placeholder, 40, 40);
            lv_obj_set_style_bg_color(icon_placeholder, ESPWIN_COLOR_PRIMARY, 0);
            lv_obj_set_style_bg_opa(icon_placeholder, LV_OPA_COVER, 0);
            lv_obj_set_style_radius(icon_placeholder, 20, 0);
            lv_obj_set_style_border_width(icon_placeholder, 0, 0);
            
            lv_obj_t *icon_label = lv_label_create(icon_placeholder);
            lv_label_set_text_fmt(icon_label, "%c", app->name[0]);
            lv_obj_set_style_text_color(icon_label, ESPWIN_COLOR_TEXT_DARK, 0);
            lv_obj_center(icon_label);
        }
        
        lv_obj_t *name_label = lv_label_create(tile);
        lv_label_set_text(name_label, app->name);
        lv_obj_set_style_text_color(name_label, ESPWIN_COLOR_TEXT, 0);
        lv_obj_set_style_text_align(name_label, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(name_label, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(name_label, TILE_WIDTH - 16);
    }
    
    lv_obj_t *footer = lv_obj_create(scr);
    lv_obj_set_size(footer, ESPWIN_DISPLAY_WIDTH, HOME_FOOTER_HEIGHT);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(footer, ESPWIN_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(footer, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(footer, 0, 0);
    lv_obj_set_style_radius(footer, 0, 0);
    lv_obj_set_style_pad_all(footer, 0, 0);
    lv_obj_add_flag(footer, LV_OBJ_FLAG_HIDDEN);
    
    lv_coord_t footer_y = lv_obj_get_y(footer);
    ESPWIN_DEBUG_LOG(TAG, "Footer placeholder at Y=%d (persistent footer in top layer)", footer_y);
    
    lv_obj_t *footer_label = lv_label_create(footer);
    lv_label_set_text(footer_label, "HOME");
    lv_obj_set_style_text_color(footer_label, ESPWIN_COLOR_TEXT, 0);
    lv_obj_set_style_text_font(footer_label, &lv_font_montserrat_14, 0);
    lv_obj_center(footer_label);
    
    lv_timer_handler();
    ESPWIN_DEBUG_LOG(TAG, "Home screen shown - tap area (%d,%d) to (%d,%d) for first tile", 
                     10, 10, 110, 100);
    ESP_LOGI(TAG, "Home screen shown");
}

