#include "espwin_app_file_explorer.h"
#include "espwin_ui_os_manager.h"
#include "espwin_ui_window_manager.h"
#include "espwin_ui_footer_nav.h"
#include "espwin_ui_fileview.h"
#include "espwin_bsp.h"
#include "espwin_sdcard.h"
#include "espwin_app_runtime.h"
#include "espwin_ui_theme.h"
#include "lvgl.h"
#include "esp_log.h"
#include <dirent.h>
#include <string.h>

static const char *TAG = "file_explorer_app";

static lv_obj_t *file_list = NULL;
static char current_path[256] = ESPWIN_SD_MOUNT_POINT;

static void update_file_list(void);
static void file_item_clicked(lv_event_t *e);
static void nav_button_handler(espwin_nav_btn_t btn);

void espwin_app_file_explorer_init(void) {
    ESP_LOGI(TAG, "Initializing File Explorer app");
    
    espwin_app_info_t app_info = {
        .name = "Files",
        .icon = NULL,
        .launch_cb = espwin_app_file_explorer_launch,
        .close_cb = espwin_app_file_explorer_close,
        .flags = 0
    };
    
    esp_err_t ret = espwin_os_register_app(&app_info);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register File Explorer app");
    } else {
        ESP_LOGI(TAG, "File Explorer app registered");
    }
}

void espwin_app_file_explorer_launch(void) {
    ESP_LOGI(TAG, "Launching File Explorer app");
    
    lv_obj_t *content = espwin_window_create("Files", WINDOW_MODE_WINDOWED, true);
    espwin_window_set_close_cb(espwin_app_file_explorer_close);
    
    if (content == NULL) {
        ESP_LOGE(TAG, "Failed to create window");
        return;
    }
    
    file_list = lv_list_create(content);
    lv_obj_set_size(file_list, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(file_list, ESPWIN_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(file_list, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(file_list, 0, 0);
    lv_obj_set_style_pad_all(file_list, 5, 0);
    
    strncpy(current_path, ESPWIN_SD_MOUNT_POINT, sizeof(current_path) - 1);
    update_file_list();
    
    espwin_footer_nav_set_buttons(NAV_BTN_MASK_BACK | NAV_BTN_MASK_UP | NAV_BTN_MASK_DOWN | NAV_BTN_MASK_LEFT);
    espwin_footer_nav_set_callback(nav_button_handler);
    
    lv_timer_handler();
}

void espwin_app_file_explorer_close(void) {
    ESP_LOGI(TAG, "Closing File Explorer app");
    
    // Clear our state
    if (file_list != NULL && lv_obj_is_valid(file_list)) {
        file_list = NULL;
    }
    
    // Clear footer callback
    espwin_footer_nav_set_callback(NULL);
}

static void update_file_list(void) {
    if (file_list == NULL || !lv_obj_is_valid(file_list)) {
        ESP_LOGW(TAG, "file_list is invalid, cannot update");
        return;
    }
    
    lv_obj_clean(file_list);
    
    ESP_LOGI(TAG, "Listing directory: %s", current_path);
    
    DIR *dir = opendir(current_path);
    if (dir == NULL) {
        ESP_LOGE(TAG, "Failed to open directory: %s", current_path);
        lv_list_add_text(file_list, "Error opening directory");
        return;
    }
    
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0) continue;
        
        char full_path[512];
        snprintf(full_path, sizeof(full_path), "%s/%s", current_path, entry->d_name);
        
        const char *icon = (entry->d_type == DT_DIR) ? LV_SYMBOL_DIRECTORY : LV_SYMBOL_FILE;
        
        char item_text[280];
        snprintf(item_text, sizeof(item_text), "%s %s", icon, entry->d_name);
        
        lv_obj_t *btn = lv_list_add_btn(file_list, NULL, item_text);
        lv_obj_set_style_bg_color(btn, ESPWIN_COLOR_BG, 0);
        lv_obj_set_style_bg_color(btn, ESPWIN_COLOR_PRIMARY, LV_STATE_PRESSED);
        lv_obj_set_style_text_color(btn, ESPWIN_COLOR_TEXT, 0);
        lv_obj_set_style_border_width(btn, 0, 0);
        lv_obj_set_style_pad_all(btn, 8, 0);
        
        char *path_copy = malloc(strlen(full_path) + 1);
        strcpy(path_copy, full_path);
        lv_obj_set_user_data(btn, path_copy);
        
        lv_obj_add_event_cb(btn, file_item_clicked, LV_EVENT_CLICKED, (void*)(intptr_t)entry->d_type);
    }
    
    closedir(dir);
    lv_timer_handler();
}

static void file_item_clicked(lv_event_t *e) {
    lv_obj_t *btn = lv_event_get_target(e);
    char *path = (char*)lv_obj_get_user_data(btn);
    uint8_t type = (uint8_t)(intptr_t)lv_event_get_user_data(e);
    
    ESP_LOGI(TAG, "Clicked: %s (type: %d)", path, type);
    
    if (type == DT_DIR) {
        strncpy(current_path, path, sizeof(current_path) - 1);
        update_file_list();
    } else {
        if (strstr(path, ".elf") != NULL) {
            ESP_LOGI(TAG, "Loading ELF app: %s", path);
            espwin_app_load_and_run(path);
            espwin_app_file_explorer_launch();
        } else {
            espwin_ui_fileview_show(path);
        }
    }
}

static void nav_button_handler(espwin_nav_btn_t btn) {
    ESP_LOGI(TAG, "Nav button pressed: %d", btn);
    
    switch (btn) {
        case ESPWIN_NAV_BTN_BACK:
        case ESPWIN_NAV_BTN_LEFT: {
            // Check if we're viewing a file (no file_list) - go back to directory
            if (file_list == NULL || !lv_obj_is_valid(file_list)) {
                ESP_LOGI(TAG, "Returning from file view or invalid state");
                espwin_os_show_home();
                return;
            }
            
            char *last_slash = strrchr(current_path, '/');
            
            if (last_slash != NULL && last_slash != current_path) {
                if (strcmp(current_path, ESPWIN_SD_MOUNT_POINT) == 0) {
                    // At root, go back to home
                    espwin_os_show_home();
                    return;
                }
                *last_slash = '\0';
                update_file_list();
            } else {
                // At root, go back to home  
                espwin_os_show_home();
            }
            break;
        }
        
        case ESPWIN_NAV_BTN_UP: {
            ESP_LOGI(TAG, "Scrolling UP in file list");
            if (file_list && lv_obj_is_valid(file_list)) {
                lv_obj_scroll_by(file_list, 0, 50, LV_ANIM_ON);
            }
            break;
        }
        
        case ESPWIN_NAV_BTN_DOWN: {
            ESP_LOGI(TAG, "Scrolling DOWN in file list");
            if (file_list && lv_obj_is_valid(file_list)) {
                lv_obj_scroll_by(file_list, 0, -50, LV_ANIM_ON);
            }
            break;
        }
        
        case ESPWIN_NAV_BTN_OK:
        case ESPWIN_NAV_BTN_RIGHT:
        default:
            break;
    }
}

