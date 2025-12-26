#pragma once

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NAV_BTN_MASK_BACK   (1 << 0)
#define NAV_BTN_MASK_UP     (1 << 1)
#define NAV_BTN_MASK_DOWN   (1 << 2)
#define NAV_BTN_MASK_LEFT   (1 << 3)
#define NAV_BTN_MASK_RIGHT  (1 << 4)
#define NAV_BTN_MASK_OK     (1 << 5)
#define NAV_BTN_MASK_ALL    0x3F

typedef enum {
    ESPWIN_NAV_BTN_BACK = 0,
    ESPWIN_NAV_BTN_UP,
    ESPWIN_NAV_BTN_DOWN,
    ESPWIN_NAV_BTN_LEFT,
    ESPWIN_NAV_BTN_RIGHT,
    ESPWIN_NAV_BTN_OK
} espwin_nav_btn_t;

typedef void (*espwin_nav_callback_t)(espwin_nav_btn_t button);

/**
 * Initialize the footer navigation (called once by OS)
 * This creates a persistent footer that's always visible like Android
 */
void espwin_footer_nav_init(void);

/**
 * Set callback for nav button presses
 * Apps call this to register their button handler
 */
void espwin_footer_nav_set_callback(espwin_nav_callback_t callback);

/**
 * Enable/disable specific buttons
 * Apps can customize which buttons are visible
 */
void espwin_footer_nav_set_buttons(uint32_t button_mask);

/**
 * Get the footer height (so apps know available screen space)
 */
int espwin_footer_nav_get_height(void);

#ifdef __cplusplus
}
#endif
