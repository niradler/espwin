#include "espwin_bsp.h"
#include "esp_log.h"

static const char *TAG = "espwin_bsp";

static espwin_bsp_config_t bsp_config = {
    .display_width = ESPWIN_DISPLAY_WIDTH,
    .display_height = ESPWIN_DISPLAY_HEIGHT,
    
    .display_mosi = ESPWIN_PIN_LCD_MOSI,
    .display_sclk = ESPWIN_PIN_LCD_SCLK,
    .display_cs = ESPWIN_PIN_LCD_CS,
    .display_dc = ESPWIN_PIN_LCD_DC,
    .display_rst = ESPWIN_PIN_LCD_RST,
    .display_bl = ESPWIN_PIN_LCD_BL,
    
    .touch_cs = ESPWIN_PIN_TOUCH_CS,
    .touch_irq = ESPWIN_PIN_TOUCH_IRQ,
    .touch_mosi = ESPWIN_PIN_TOUCH_MOSI,
    .touch_miso = ESPWIN_PIN_TOUCH_MISO,
    .touch_clk = ESPWIN_PIN_TOUCH_CLK,
    
    .sd_miso = ESPWIN_PIN_SD_MISO,
    .sd_mosi = ESPWIN_PIN_SD_MOSI,
    .sd_sclk = ESPWIN_PIN_SD_SCLK,
    .sd_cs = ESPWIN_PIN_SD_CS,
    
    .led_pin = ESPWIN_PIN_LED,
    
    .lcd_spi_host = SPI2_HOST,
    .sd_spi_host = SPI3_HOST,
    .touch_spi_host = SPI2_HOST,
};

esp_err_t espwin_bsp_init(void) {
    ESP_LOGI(TAG, "Initializing BSP for CYD 2USB");
    
    gpio_config_t led_conf = {
        .pin_bit_mask = (1ULL << ESPWIN_PIN_LED),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&led_conf);
    gpio_set_level(ESPWIN_PIN_LED, 0);
    
    ESP_LOGI(TAG, "BSP initialization complete");
    return ESP_OK;
}

const espwin_bsp_config_t* espwin_bsp_get_config(void) {
    return &bsp_config;
}

