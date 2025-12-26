idf_component_register(
    SRCS "espwin_sdcard.c"
    INCLUDE_DIRS "include"
    REQUIRES 
        fatfs 
        sdmmc 
        espwin_bsp
)

