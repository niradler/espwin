idf_component_register(
    SRCS "espwin_touch.c"
    INCLUDE_DIRS "include"
    REQUIRES 
        driver 
        lvgl 
        espwin_bsp
        espwin_display
)

