#pragma once

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ESPWIN_DISPLAY_WIDTH  320
#define ESPWIN_DISPLAY_HEIGHT 240

#define ESPWIN_PIN_LCD_MOSI   13
#define ESPWIN_PIN_LCD_SCLK   14
#define ESPWIN_PIN_LCD_CS     15
#define ESPWIN_PIN_LCD_DC     2
#define ESPWIN_PIN_LCD_RST    -1
#define ESPWIN_PIN_LCD_BL     21

#define ESPWIN_PIN_TOUCH_CS   33
#define ESPWIN_PIN_TOUCH_IRQ  36
#define ESPWIN_PIN_TOUCH_MOSI 32
#define ESPWIN_PIN_TOUCH_MISO 39
#define ESPWIN_PIN_TOUCH_CLK  25

#define ESPWIN_PIN_SD_MISO    19
#define ESPWIN_PIN_SD_MOSI    23
#define ESPWIN_PIN_SD_SCLK    18
#define ESPWIN_PIN_SD_CS      5

#define ESPWIN_PIN_LED        4

#define ESPWIN_SPI_CLOCK_HZ   40000000

typedef struct {
    uint16_t display_width;
    uint16_t display_height;
    
    gpio_num_t display_mosi;
    gpio_num_t display_sclk;
    gpio_num_t display_cs;
    gpio_num_t display_dc;
    gpio_num_t display_rst;
    gpio_num_t display_bl;
    
    gpio_num_t touch_cs;
    gpio_num_t touch_irq;
    gpio_num_t touch_mosi;
    gpio_num_t touch_miso;
    gpio_num_t touch_clk;
    
    gpio_num_t sd_miso;
    gpio_num_t sd_mosi;
    gpio_num_t sd_sclk;
    gpio_num_t sd_cs;
    
    gpio_num_t led_pin;
    
    spi_host_device_t lcd_spi_host;
    spi_host_device_t sd_spi_host;
    spi_host_device_t touch_spi_host;
} espwin_bsp_config_t;

esp_err_t espwin_bsp_init(void);
const espwin_bsp_config_t* espwin_bsp_get_config(void);

#ifdef __cplusplus
}
#endif

