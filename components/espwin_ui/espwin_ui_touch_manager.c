#include "espwin_ui_touch_manager.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <math.h>

static const char *TAG = "touch_manager";

#define LONG_PRESS_THRESHOLD_MS 500
#define DOUBLE_TAP_THRESHOLD_MS 300
#define SWIPE_MIN_DISTANCE 50
#define TAP_MAX_DISTANCE 10

typedef struct {
    bool is_pressed;
    lv_point_t press_point;
    int64_t press_time;
    int64_t last_tap_time;
    lv_point_t last_tap_point;
    bool long_press_triggered;
} touch_state_t;

static touch_state_t touch_state = {0};
static espwin_touch_gesture_cb_t gesture_callback = NULL;
static lv_indev_t *touch_indev = NULL;

static void touch_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    
    if (touch_indev == NULL || gesture_callback == NULL) {
        return;
    }
    
    lv_indev_data_t data;
    _lv_indev_read(touch_indev, &data);
    
    int64_t current_time = esp_timer_get_time() / 1000;
    
    if (code == LV_EVENT_PRESSED) {
        touch_state.is_pressed = true;
        touch_state.press_point = data.point;
        touch_state.press_time = current_time;
        touch_state.long_press_triggered = false;
        
        ESP_LOGI(TAG, "Touch pressed at (%d, %d)", data.point.x, data.point.y);
    }
    else if (code == LV_EVENT_PRESSING) {
        if (!touch_state.is_pressed) return;
        
        int64_t press_duration = current_time - touch_state.press_time;
        
        if (press_duration >= LONG_PRESS_THRESHOLD_MS && !touch_state.long_press_triggered) {
            int dx = abs(data.point.x - touch_state.press_point.x);
            int dy = abs(data.point.y - touch_state.press_point.y);
            
            if (dx < TAP_MAX_DISTANCE && dy < TAP_MAX_DISTANCE) {
                touch_state.long_press_triggered = true;
                ESP_LOGI(TAG, "Long press detected");
                gesture_callback(TOUCH_GESTURE_LONG_PRESS, touch_state.press_point);
            }
        }
    }
    else if (code == LV_EVENT_RELEASED) {
        if (!touch_state.is_pressed) return;
        
        int dx = data.point.x - touch_state.press_point.x;
        int dy = data.point.y - touch_state.press_point.y;
        int distance = sqrt(dx * dx + dy * dy);
        int64_t press_duration = current_time - touch_state.press_time;
        
        ESP_LOGI(TAG, "Touch released: distance=%d, duration=%lld ms", distance, press_duration);
        
        if (touch_state.long_press_triggered) {
            touch_state.is_pressed = false;
            return;
        }
        
        if (distance >= SWIPE_MIN_DISTANCE) {
            if (abs(dx) > abs(dy)) {
                if (dx > 0) {
                    ESP_LOGI(TAG, "Swipe right detected");
                    gesture_callback(TOUCH_GESTURE_SWIPE_RIGHT, touch_state.press_point);
                } else {
                    ESP_LOGI(TAG, "Swipe left detected");
                    gesture_callback(TOUCH_GESTURE_SWIPE_LEFT, touch_state.press_point);
                }
            } else {
                if (dy > 0) {
                    ESP_LOGI(TAG, "Swipe down detected");
                    gesture_callback(TOUCH_GESTURE_SWIPE_DOWN, touch_state.press_point);
                } else {
                    ESP_LOGI(TAG, "Swipe up detected");
                    gesture_callback(TOUCH_GESTURE_SWIPE_UP, touch_state.press_point);
                }
            }
        }
        else if (distance < TAP_MAX_DISTANCE && press_duration < LONG_PRESS_THRESHOLD_MS) {
            int64_t time_since_last_tap = current_time - touch_state.last_tap_time;
            int tap_dx = abs(data.point.x - touch_state.last_tap_point.x);
            int tap_dy = abs(data.point.y - touch_state.last_tap_point.y);
            
            if (time_since_last_tap < DOUBLE_TAP_THRESHOLD_MS && 
                tap_dx < TAP_MAX_DISTANCE && tap_dy < TAP_MAX_DISTANCE) {
                ESP_LOGI(TAG, "Double tap detected");
                gesture_callback(TOUCH_GESTURE_DOUBLE_TAP, data.point);
                touch_state.last_tap_time = 0;
            } else {
                ESP_LOGI(TAG, "Tap detected");
                gesture_callback(TOUCH_GESTURE_TAP, data.point);
                touch_state.last_tap_time = current_time;
                touch_state.last_tap_point = data.point;
            }
        }
        
        touch_state.is_pressed = false;
    }
}

esp_err_t espwin_touch_manager_init(void) {
    ESP_LOGI(TAG, "Initializing touch gesture manager");
    
    touch_indev = lv_indev_get_next(NULL);
    if (touch_indev == NULL) {
        ESP_LOGE(TAG, "No touch input device found");
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Touch gesture manager initialized");
    return ESP_OK;
}

void espwin_touch_manager_update_screen(void) {
    if (touch_indev == NULL) {
        return;
    }
    
    lv_obj_t *screen = lv_scr_act();
    lv_obj_remove_event_cb(screen, touch_event_cb);
    lv_obj_add_event_cb(screen, touch_event_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(screen, touch_event_cb, LV_EVENT_PRESSING, NULL);
    lv_obj_add_event_cb(screen, touch_event_cb, LV_EVENT_RELEASED, NULL);
}

void espwin_touch_manager_register_gesture_cb(espwin_touch_gesture_cb_t callback) {
    gesture_callback = callback;
    ESP_LOGI(TAG, "Gesture callback registered");
}

void espwin_touch_manager_unregister_gesture_cb(void) {
    gesture_callback = NULL;
    ESP_LOGI(TAG, "Gesture callback unregistered");
}

