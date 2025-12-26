idf_component_register(
    SRCS "espwin_display.c"
    INCLUDE_DIRS "include"
    REQUIRES 
        driver 
        esp_lcd 
        lvgl 
        espwin_bsp
)

