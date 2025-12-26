#include "espwin_touch.h"
#include "espwin_bsp.h"
#include "espwin_display.h"
#include "esp_log.h"
#include "lvgl.h"
#include "driver/gpio.h"
#include "rom/ets_sys.h"

static const char *TAG = "espwin_touch";

#define XPT2046_CMD_X 0xD0
#define XPT2046_CMD_Y 0x90

static const espwin_bsp_config_t *bsp = NULL;

static inline void spi_delay(void) {
    ets_delay_us(1);
}

static void touch_spi_write_byte(uint8_t data) {
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(bsp->touch_clk, 0);
        gpio_set_level(bsp->touch_mosi, (data >> i) & 0x01);
        spi_delay();
        gpio_set_level(bsp->touch_clk, 1);
        spi_delay();
    }
}

static uint8_t touch_spi_read_byte(void) {
    uint8_t data = 0;
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(bsp->touch_clk, 0);
        spi_delay();
        gpio_set_level(bsp->touch_clk, 1);
        if (gpio_get_level(bsp->touch_miso)) {
            data |= (1 << i);
        }
        spi_delay();
    }
    return data;
}

static uint16_t xpt2046_read_data(uint8_t cmd) {
    gpio_set_level(bsp->touch_cs, 0);
    spi_delay();
    
    touch_spi_write_byte(cmd);
    
    uint8_t high = touch_spi_read_byte();
    uint8_t low = touch_spi_read_byte();
    
    gpio_set_level(bsp->touch_cs, 1);
    
    uint16_t val = ((high << 8) | low) >> 3;
    return val & 0x0FFF;
}

static void touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
    if (gpio_get_level(bsp->touch_irq)) {
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }
    
    const int samples = 3;
    uint32_t sum_x = 0, sum_y = 0;
    
    for (int i = 0; i < samples; i++) {
        sum_x += xpt2046_read_data(XPT2046_CMD_X);
        sum_y += xpt2046_read_data(XPT2046_CMD_Y);
    }
    
    uint16_t x_raw = sum_x / samples;
    uint16_t y_raw = sum_y / samples;
    
    if (x_raw < 100 || y_raw < 100) {
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }
    
    int16_t x = (x_raw * ESPWIN_DISPLAY_WIDTH) / 4096;
    int16_t y = ESPWIN_DISPLAY_HEIGHT - ((y_raw * ESPWIN_DISPLAY_HEIGHT) / 4096);
    
    if (x < 0) x = 0;
    if (x >= ESPWIN_DISPLAY_WIDTH) x = ESPWIN_DISPLAY_WIDTH - 1;
    if (y < 0) y = 0;
    if (y >= ESPWIN_DISPLAY_HEIGHT) y = ESPWIN_DISPLAY_HEIGHT - 1;
    
    data->point.x = x;
    data->point.y = y;
    data->state = LV_INDEV_STATE_PRESSED;
    
    ESP_LOGI(TAG, "Touch: raw(%d,%d) -> screen(%d,%d)", x_raw, y_raw, x, y);
}

esp_err_t espwin_touch_init(void) {
    ESP_LOGI(TAG, "Initializing touch controller (XPT2046 - Software SPI)");
    
    bsp = espwin_bsp_get_config();
    
    ESP_LOGI(TAG, "Touch pins: MOSI=%d, MISO=%d, CLK=%d, CS=%d, IRQ=%d",
             bsp->touch_mosi, bsp->touch_miso, bsp->touch_clk, 
             bsp->touch_cs, bsp->touch_irq);
    
    gpio_config_t io_conf = {0};
    
    io_conf.pin_bit_mask = (1ULL << bsp->touch_mosi) | 
                           (1ULL << bsp->touch_clk) | 
                           (1ULL << bsp->touch_cs);
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&io_conf);
    
    io_conf.pin_bit_mask = (1ULL << bsp->touch_miso);
    io_conf.mode = GPIO_MODE_INPUT;
    gpio_config(&io_conf);
    
    io_conf.pin_bit_mask = (1ULL << bsp->touch_irq);
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&io_conf);
    
    gpio_set_level(bsp->touch_cs, 1);
    gpio_set_level(bsp->touch_clk, 1);
    gpio_set_level(bsp->touch_mosi, 0);
    
    vTaskDelay(pdMS_TO_TICKS(100));
    
    uint16_t test_x = xpt2046_read_data(XPT2046_CMD_X);
    uint16_t test_y = xpt2046_read_data(XPT2046_CMD_Y);
    ESP_LOGI(TAG, "Touch test read: X=%d, Y=%d", test_x, test_y);
    
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touch_read_cb;
    lv_indev_drv_register(&indev_drv);
    
    ESP_LOGI(TAG, "Touch initialization complete");
    return ESP_OK;
}

