#include "espwin_sdcard.h"
#include "espwin_bsp.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdspi_host.h"
#include <sys/stat.h>

static const char *TAG = "espwin_sdcard";
static sdmmc_card_t *card = NULL;

esp_err_t espwin_sdcard_mount(void) {
    ESP_LOGI(TAG, "Mounting SD card");
    
    const espwin_bsp_config_t *bsp = espwin_bsp_get_config();
    
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 10,
        .allocation_unit_size = 16 * 1024
    };
    
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = bsp->sd_mosi,
        .miso_io_num = bsp->sd_miso,
        .sclk_io_num = bsp->sd_sclk,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000,
    };
    
    esp_err_t ret = spi_bus_initialize(bsp->sd_spi_host, &bus_cfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        if (ret == ESP_ERR_INVALID_STATE) {
            ESP_LOGW(TAG, "SPI bus already initialized, continuing");
        } else {
            ESP_LOGE(TAG, "Failed to initialize SPI bus: %s", esp_err_to_name(ret));
            return ret;
        }
    }
    
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = bsp->sd_spi_host;
    
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = bsp->sd_cs;
    slot_config.host_id = bsp->sd_spi_host;
    
    ret = esp_vfs_fat_sdspi_mount(ESPWIN_SD_MOUNT_POINT, &host, &slot_config, &mount_config, &card);
    
    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "Failed to mount filesystem");
        } else {
            ESP_LOGE(TAG, "Failed to initialize SD card: %s", esp_err_to_name(ret));
        }
        return ret;
    }
    
    sdmmc_card_print_info(stdout, card);
    ESP_LOGI(TAG, "SD card mounted successfully");
    
    return ESP_OK;
}

esp_err_t espwin_sdcard_unmount(void) {
    if (card == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    
    esp_err_t ret = esp_vfs_fat_sdcard_unmount(ESPWIN_SD_MOUNT_POINT, card);
    card = NULL;
    
    const espwin_bsp_config_t *bsp = espwin_bsp_get_config();
    spi_bus_free(bsp->sd_spi_host);
    
    return ret;
}

void espwin_sdcard_setup_dirs(void) {
    struct stat st;
    
    if (stat(ESPWIN_SD_MOUNT_POINT "/system", &st) != 0) {
        mkdir(ESPWIN_SD_MOUNT_POINT "/system", 0775);
        ESP_LOGI(TAG, "Created /system directory");
    }
    
    if (stat(ESPWIN_SD_MOUNT_POINT "/apps", &st) != 0) {
        mkdir(ESPWIN_SD_MOUNT_POINT "/apps", 0775);
        ESP_LOGI(TAG, "Created /apps directory");
    }
    
    if (stat(ESPWIN_SD_MOUNT_POINT "/data", &st) != 0) {
        mkdir(ESPWIN_SD_MOUNT_POINT "/data", 0775);
        ESP_LOGI(TAG, "Created /data directory");
    }
}

