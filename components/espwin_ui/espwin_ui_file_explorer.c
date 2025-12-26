#include "espwin_ui.h"
#include "espwin_display.h"
#include "espwin_bsp.h"
#include "espwin_sdcard.h"
#include "espwin_app_runtime.h"
#include "espwin_ui_theme.h"
#include "espwin_ui_fileview.h"
#include "lvgl.h"
#include "esp_log.h"
#include <dirent.h>
#include <string.h>

static const char *TAG = "file_explorer";

static lv_obj_t *file_list = NULL;
static char current_path[256] = ESPWIN_SD_MOUNT_POINT;

static void update_file_list(void);
static void file_item_clicked(lv_event_t *e);
static void back_button_clicked(lv_event_t *e);

void espwin_ui_file_explorer_start(void) {
    ESP_LOGI(TAG, "Starting file explorer");
    
    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x000000), 0);
    
    lv_obj_t *header = lv_obj_create(scr);
    lv_obj_set_size(header, ESPWIN_DISPLAY_WIDTH, 40);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(header, lv_color_hex(0x000000), 0);
    lv_obj_set_style_border_width(header, 0, 0);
    lv_obj_set_style_radius(header, 0, 0);
    lv_obj_set_style_pad_all(header, 0, 0);
    
    lv_obj_t *title = lv_label_create(header);
    lv_label_set_text(title, "FILES");
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, 0);
    lv_obj_align(title, LV_ALIGN_LEFT_MID, 10, 0);
    
    lv_obj_t *back_btn = lv_btn_create(header);
    lv_obj_set_size(back_btn, 50, 30);
    lv_obj_align(back_btn, LV_ALIGN_RIGHT_MID, -5, 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0xFF8C00), 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0xFFAA33), LV_STATE_PRESSED);
    lv_obj_set_style_radius(back_btn, 4, 0);
    lv_obj_set_style_shadow_width(back_btn, 0, 0);
    lv_obj_add_event_cb(back_btn, back_button_clicked, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "BACK");
    lv_obj_set_style_text_color(back_label, lv_color_hex(0x000000), 0);
    lv_obj_center(back_label);
    
    file_list = lv_list_create(scr);
    lv_obj_set_size(file_list, ESPWIN_DISPLAY_WIDTH, ESPWIN_DISPLAY_HEIGHT - 40);
    lv_obj_align(file_list, LV_ALIGN_TOP_MID, 0, 40);
    lv_obj_set_style_bg_color(file_list, lv_color_hex(0x000000), 0);
    lv_obj_set_style_border_width(file_list, 0, 0);
    lv_obj_set_style_pad_all(file_list, 5, 0);
    
    update_file_list();
    
    lv_timer_handler();
}

static void update_file_list(void) {
    if (file_list == NULL) return;
    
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
        
        const char *icon = (entry->d_type == DT_DIR) ? ">" : " ";
        
        char item_text[280];
        snprintf(item_text, sizeof(item_text), "%s %s", icon, entry->d_name);
        
        lv_obj_t *btn = lv_list_add_btn(file_list, NULL, item_text);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x000000), 0);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0xFF8C00), LV_STATE_PRESSED);
        lv_obj_set_style_text_color(btn, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_width(btn, 0, 0);
        lv_obj_set_style_pad_all(btn, 8, 0);
        
        char *path_copy = malloc(strlen(full_path) + 1);
        strcpy(path_copy, full_path);
        lv_obj_set_user_data(btn, path_copy);
        
        lv_obj_add_event_cb(btn, file_item_clicked, LV_EVENT_CLICKED, (void*)(intptr_t)entry->d_type);
    }
    
    closedir(dir);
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
            espwin_ui_file_explorer_start();
        } else {
            espwin_ui_fileview_show(path);
        }
    }
}

static void back_button_clicked(lv_event_t *e) {
    char *last_slash = strrchr(current_path, '/');
    
    if (last_slash != NULL && last_slash != current_path) {
        if (strcmp(current_path, ESPWIN_SD_MOUNT_POINT) == 0) {
            return;
        }
        *last_slash = '\0';
        update_file_list();
    }
}

