idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES
        espwin_init
        espwin_bsp
        espwin_display
        espwin_touch
        espwin_sdcard
        espwin_ui
        espwin_app_runtime
        espwin_api
)

