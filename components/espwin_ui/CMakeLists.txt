idf_component_register(
    SRCS 
        "espwin_ui.c"
        "espwin_ui_file_explorer.c"
        "espwin_ui_modal.c"
        "espwin_ui_fileview.c"
    INCLUDE_DIRS "include"
    REQUIRES 
        lvgl 
        espwin_display
        espwin_sdcard
        espwin_app_runtime
        espwin_bsp
)

