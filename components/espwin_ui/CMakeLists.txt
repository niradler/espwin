idf_component_register(
    SRCS 
        "espwin_ui.c"
        "espwin_ui_modal.c"
        "espwin_ui_fileview.c"
        "espwin_ui_os_manager.c"
        "espwin_ui_home.c"
        "espwin_ui_window_manager.c"
        "espwin_ui_footer_nav.c"
        "espwin_ui_touch_manager.c"
        "espwin_app_file_explorer.c"
    INCLUDE_DIRS "include"
    REQUIRES 
        lvgl 
        espwin_display
        espwin_sdcard
        espwin_app_runtime
        espwin_bsp
)

