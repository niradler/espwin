idf_component_register(
    SRCS 
        "espwin_api_display.c"
        "espwin_api_system.c"
    INCLUDE_DIRS "include"
    REQUIRES 
        lvgl
        espwin_display
)

