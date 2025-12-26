#pragma once

#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TOUCH_GESTURE_TAP,
    TOUCH_GESTURE_LONG_PRESS,
    TOUCH_GESTURE_DOUBLE_TAP,
    TOUCH_GESTURE_SWIPE_LEFT,
    TOUCH_GESTURE_SWIPE_RIGHT,
    TOUCH_GESTURE_SWIPE_UP,
    TOUCH_GESTURE_SWIPE_DOWN
} espwin_touch_gesture_t;

typedef void (*espwin_touch_gesture_cb_t)(espwin_touch_gesture_t gesture, lv_point_t point);

esp_err_t espwin_touch_manager_init(void);
void espwin_touch_manager_register_gesture_cb(espwin_touch_gesture_cb_t callback);
void espwin_touch_manager_unregister_gesture_cb(void);
void espwin_touch_manager_update_screen(void);

#ifdef __cplusplus
}
#endif

