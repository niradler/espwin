#include "espwin_touch.h"
#include "espwin_bsp.h"
#include "espwin_display.h"
#include "esp_log.h"
#include "lvgl.h"
#include "driver/spi_master.h"

static const char *TAG = "espwin_touch";

#define XPT2046_CMD_X 0x90
#define XPT2046_CMD_Y 0xD0

static spi_device_handle_t touch_spi = NULL;

static uint16_t xpt2046_read_data(uint8_t cmd) {
    uint8_t tx_buf[4] = {cmd, 0x00, 0x00, 0x00};
    uint8_t rx_buf[4] = {0};
    
    spi_transaction_t trans = {
        .length = 32,
        .tx_buffer = tx_buf,
        .rx_buffer = rx_buf,
    };
    
    esp_err_t ret = spi_device_transmit(touch_spi, &trans);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI error: %s", esp_err_to_name(ret));
        return 0;
    }
    
    ESP_LOGI(TAG, "rx: %02X %02X %02X %02X", rx_buf[0], rx_buf[1], rx_buf[2], rx_buf[3]);
    
    uint16_t val = ((rx_buf[1] << 8) | rx_buf[2]) >> 3;
    return val & 0x0FFF;
}

static void touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
    const espwin_bsp_config_t *bsp = espwin_bsp_get_config();
    
    int irq_level = gpio_get_level(bsp->touch_irq);
    
    if (irq_level) {
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }
    
    uint16_t x_raw = xpt2046_read_data(XPT2046_CMD_X);
    uint16_t y_raw = xpt2046_read_data(XPT2046_CMD_Y);
    
    ESP_LOGI(TAG, "Touch: x_raw=%d y_raw=%d", x_raw, y_raw);
    
    if (x_raw < 4000 && y_raw < 4000 && x_raw > 100 && y_raw > 100) {
        int16_t x = ((x_raw - 200) * ESPWIN_DISPLAY_WIDTH) / 3700;
        int16_t y = ((y_raw - 200) * ESPWIN_DISPLAY_HEIGHT) / 3700;
        
        if (x < 0) x = 0;
        if (x >= ESPWIN_DISPLAY_WIDTH) x = ESPWIN_DISPLAY_WIDTH - 1;
        if (y < 0) y = 0;
        if (y >= ESPWIN_DISPLAY_HEIGHT) y = ESPWIN_DISPLAY_HEIGHT - 1;
        
        data->point.x = x;
        data->point.y = y;
        data->state = LV_INDEV_STATE_PRESSED;
        
        ESP_LOGI(TAG, "Touch: (%d,%d)", x, y);
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

esp_err_t espwin_touch_init(void) {
    ESP_LOGI(TAG, "Initializing touch driver");
    
    const espwin_bsp_config_t *bsp = espwin_bsp_get_config();
    
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << bsp->touch_irq),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    
    spi_bus_config_t buscfg = {
        .mosi_io_num = bsp->touch_mosi,
        .miso_io_num = bsp->touch_miso,
        .sclk_io_num = bsp->touch_clk,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 32,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(bsp->touch_spi_host, &buscfg, SPI_DMA_DISABLED));
    
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 2500000,
        .mode = 0,
        .spics_io_num = bsp->touch_cs,
        .queue_size = 3,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(bsp->touch_spi_host, &devcfg, &touch_spi));
    
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touch_read_cb;
    lv_indev_drv_register(&indev_drv);
    
    ESP_LOGI(TAG, "Touch initialization complete");
    return ESP_OK;
}

