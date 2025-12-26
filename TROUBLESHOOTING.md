# ESPWin Troubleshooting Log

This document tracks all issues encountered during development, attempted fixes, and their outcomes.

## Table of Contents

1. [Build System Issues](#build-system-issues)
2. [Display Issues](#display-issues)
3. [Touch Issues](#touch-issues)
4. [SD Card Issues](#sd-card-issues)
5. [UI Issues](#ui-issues)
6. [Current Status](#current-status)

---

## Build System Issues

### Issue: ESP-IDF Not Found

**Status:** ✅ RESOLVED

**Symptoms:**

- `idf.py` command not found
- Build system cannot locate ESP-IDF

**Attempts:**

1. ❌ Tried sourcing `export.sh` (Linux script)
2. ✅ Used `export.ps1` for PowerShell on Windows
3. ✅ Added ESP-IDF path to Makefile: `C:\Espressif\frameworks\esp-idf-v5.5.2\export.ps1`

**Solution:**

- Source ESP-IDF environment before running build commands
- Windows: `C:\Espressif\frameworks\esp-idf-v5.5.2\export.ps1`
- Linux/Mac: `. $IDF_PATH/export.sh`

---

### Issue: Python Dependencies Missing

**Status:** ✅ RESOLVED

**Symptoms:**

- `check-python-dependencies` failed
- Missing `tree_sitter_c` and `tree_sitter` packages

**Attempts:**

1. ✅ Ran `C:\Espressif\frameworks\esp-idf-v5.5.2\install.bat`
2. ✅ Installed ESP-IDF tools and Python dependencies

**Solution:**

- Run ESP-IDF installation script to install all required tools

---

### Issue: LVGL Component Not Found

**Status:** ✅ RESOLVED

**Symptoms:**

- CMake error: `Component 'lvgl' not found`

**Attempts:**

1. ✅ Used `idf.py add-dependency lvgl/lvgl` to add LVGL as managed component

**Solution:**

- ESP-IDF v5.5+ uses managed components
- Use `idf.py add-dependency` instead of git submodules

---

### Issue: Partition Table Too Large

**Status:** ✅ RESOLVED

**Symptoms:**

- Error: "Partitions tables occupies 6.0MB of flash (6291456 bytes) which does not fit in configured flash size 4MB"

**Attempts:**

1. ✅ Reduced `storage` partition size in `partitions.csv`
2. ✅ Adjusted partition layout to fit 4MB flash

**Solution:**

- Reduced storage partition from 3MB to ~1.5MB
- Ensured total partitions fit within 4MB flash

---

### Issue: Missing Include Files

**Status:** ✅ RESOLVED

**Symptoms:**

- `esp_timer_create_args_t` undeclared
- `ESPWIN_DISPLAY_WIDTH/HEIGHT` undeclared
- `lv_font_montserrat_20` undeclared

**Attempts:**

1. ✅ Added `#include "esp_timer.h"` to `espwin_display.c`
2. ✅ Added `#include "espwin_bsp.h"` to UI components
3. ✅ Changed font to `lv_font_montserrat_14` (available font)

**Solution:**

- Added missing includes
- Used correct font names from LVGL

---

## Display Issues

### Issue: Blank Screen / White Screen

**Status:** ✅ RESOLVED

**Symptoms:**

- Display initialized but shows blank/white screen
- Backlight on but no UI visible

**Attempts:**

1. ❌ Initial display initialization without LVGL timer
2. ✅ Added `lv_timer_handler()` loop in `app_main()`
3. ✅ Added `ledc_update_duty()` after `ledc_set_duty()` for backlight
4. ✅ Enabled `esp_lcd_panel_invert_color(panel_handle, true)`

**Solution:**

- LVGL requires periodic `lv_timer_handler()` calls
- Backlight PWM needs `ledc_update_duty()` to activate
- Color inversion needed for correct display colors

**Code Changes:**

```c
// main/main.c
while (1) {
    lv_timer_handler();
    vTaskDelay(pdMS_TO_TICKS(10));
}

// espwin_display.c
ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 255);
ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);  // Required!
esp_lcd_panel_invert_color(panel_handle, true);
```

---

### Issue: Messy Screen / UI Not Readable

**Status:** ✅ RESOLVED

**Symptoms:**

- UI displayed but unreadable
- Wrong resolution/orientation
- Text garbled or misaligned

**Attempts:**

1. ✅ Changed `ESPWIN_DISPLAY_WIDTH` from 240 to 320
2. ✅ Changed `ESPWIN_DISPLAY_HEIGHT` from 320 to 240
3. ✅ Set `esp_lcd_panel_swap_xy(panel_handle, true)` for landscape
4. ✅ Set `esp_lcd_panel_mirror(panel_handle, false, true)` for correct orientation

**Solution:**

- CYD 2USB display is 320x240 landscape
- Panel orientation commands needed for correct display

**Code Changes:**

```c
// espwin_bsp.h
#define ESPWIN_DISPLAY_WIDTH  320
#define ESPWIN_DISPLAY_HEIGHT 240

// espwin_display.c
esp_lcd_panel_swap_xy(panel_handle, true);
esp_lcd_panel_mirror(panel_handle, false, true);
```

---

### Issue: Wrong Colors (Magenta Tint)

**Status:** ✅ RESOLVED

**Symptoms:**

- Display shows magenta/pink tint
- Colors incorrect

**Attempts:**

1. ✅ Enabled `CONFIG_LV_COLOR_16_SWAP=y` in `sdkconfig.defaults`
2. ✅ Verified color inversion settings

**Solution:**

- LVGL 16-bit color format needs byte swap
- Enable `CONFIG_LV_COLOR_16_SWAP=y` in sdkconfig

**Code Changes:**

```c
// sdkconfig.defaults
CONFIG_LV_COLOR_16_SWAP=y
```

---

### Issue: Display Driver Selection

**Status:** ✅ RESOLVED

**Symptoms:**

- Display not working correctly
- Confusion between ST7789 and ILI9341 drivers

**Attempts:**

1. ❌ Tried `esp_lcd_new_panel_ili9341` (wrong driver)
2. ✅ Changed to `esp_lcd_new_panel_st7789` (correct for CYD 2USB)
3. ✅ Set `ESPWIN_PIN_LCD_RST` to -1 (not connected on CYD)

**Solution:**

- CYD 2USB uses ST7789 display driver
- Reset pin not connected (set to -1)

**Code Changes:**

```c
// espwin_bsp.h
#define ESPWIN_PIN_LCD_RST -1

// espwin_display.c
esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle);
```

---

## Touch Issues

### Issue: Touch Not Working - Returns Zeros

**Status:** ❌ UNRESOLVED

**Symptoms:**

- Touch IRQ triggers correctly
- SPI transactions complete without errors
- But SPI read returns all zeros: `rx: 00 00 00 00`
- Touch coordinates always (0, 0)

**Current Configuration:**

- Touch sharing display SPI bus (SPI2_HOST)
- MOSI: 13 (same as display)
- SCLK: 14 (same as display)
- MISO: 39 (different from display)
- CS: 33
- IRQ: 36

**Attempts Made:**

#### Attempt 1: Separate SPI Bus for Touch

**Status:** ❌ FAILED

**Configuration:**

- Touch SPI: SPI3_HOST (VSPI)
- Pins: MOSI(32), MISO(39), SCLK(25), CS(33), IRQ(36)

**Result:**

- SPI bus conflict with SD card (both using SPI3_HOST)
- ESP32 only has 2 usable SPI buses (SPI2_HOST/HSPI, SPI3_HOST/VSPI)
- Cannot use SPI1_HOST (used by flash)

**Code:**

```c
// espwin_bsp.c
bsp->touch_spi_host = SPI3_HOST;  // Conflicts with SD card
```

---

#### Attempt 2: Touch Sharing Display SPI Bus

**Status:** ❌ FAILED

**Configuration:**

- Touch SPI: SPI2_HOST (same as display)
- Pins: MOSI(13), SCLK(14), MISO(39), CS(33), IRQ(36)
- Display already initialized on SPI2_HOST

**Result:**

- Touch device added successfully
- SPI transactions complete without errors
- But returns all zeros: `rx: 00 00 00 00`

**Code:**

```c
// espwin_bsp.h
#define ESPWIN_PIN_TOUCH_MOSI 13  // Same as display
#define ESPWIN_PIN_TOUCH_CLK  14  // Same as display
#define ESPWIN_PIN_TOUCH_MISO 39  // Different from display

// espwin_display.c
.miso_io_num = bsp->touch_miso,  // Set to 39 for touch

// espwin_touch.c
if (bsp->touch_spi_host == bsp->lcd_spi_host &&
    bsp->touch_mosi == bsp->display_mosi &&
    bsp->touch_clk == bsp->display_sclk) {
    ESP_LOGI(TAG, "Touch sharing SPI bus with display, skipping bus initialization");
}
```

---

#### Attempt 3: SPI Bus Locking

**Status:** ❌ FAILED

**Attempt:**

- Tried `spi_bus_acquire()` and `spi_bus_release()` around touch transactions

**Result:**

- Functions don't exist in ESP-IDF v5.5.2
- Compiler error: implicit declaration

**Code:**

```c
// espwin_touch.c - REMOVED
spi_bus_acquire(bsp->touch_spi_host, portMAX_DELAY);
// ... SPI transaction ...
spi_bus_release(bsp->touch_spi_host);
```

**Note:** ESP-IDF SPI driver handles bus locking automatically

---

#### Attempt 4: Clock Speed Reduction

**Status:** ❌ FAILED

**Attempt:**

- Reduced touch SPI clock from 2.5MHz to 1MHz

**Result:**

- Still returns zeros
- XPT2046 supports up to 2MHz, but slower didn't help

**Code:**

```c
// espwin_touch.c
.clock_speed_hz = 1000000,  // Reduced from 2500000
```

---

#### Attempt 5: SPI Flags

**Status:** ❌ FAILED

**Attempt:**

- Added `SPI_DEVICE_NO_DUMMY` flag
- Tried different SPI modes

**Result:**

- No change in behavior
- Still returns zeros

**Code:**

```c
// espwin_touch.c
.flags = SPI_DEVICE_NO_DUMMY,
```

---

#### Attempt 6: GPIO Configuration

**Status:** ✅ PARTIAL

**Attempt:**

- Configured touch IRQ GPIO without pull-up/down (GPIO 36 is input-only)
- Set CS pin direction and default level

**Result:**

- GPIO configuration correct
- But touch still returns zeros

**Code:**

```c
// espwin_touch.c
gpio_config_t io_conf = {
    .pin_bit_mask = (1ULL << bsp->touch_irq),
    .mode = GPIO_MODE_INPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,  // GPIO 36 doesn't support pull-up
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE,
};

gpio_set_direction(bsp->touch_cs, GPIO_MODE_OUTPUT);
gpio_set_level(bsp->touch_cs, 1);
```

---

#### Attempt 7: Delay After SPI Transaction

**Status:** ❌ FAILED

**Attempt:**

- Added `vTaskDelay(pdMS_TO_TICKS(1))` after `spi_device_transmit` for ADC conversion time

**Result:**

- No change
- Still returns zeros

**Code:**

```c
// espwin_touch.c
esp_err_t ret = spi_device_transmit(touch_spi, &trans);
vTaskDelay(pdMS_TO_TICKS(1));  // Wait for ADC conversion
```

---

#### Attempt 8: Software SPI for Touch (Dedicated Pins)

**Status:** 🔄 TESTING

**Configuration:**

- Touch using **software SPI (bit-banging)**
- Pins: MOSI(32), MISO(39), SCLK(25), CS(33), IRQ(36)
- **NOT sharing with display** - completely separate pins

**Rationale:**

- Reference configuration confirms touch CANNOT share display SPI bus
- CYD 2USB touch uses different pins than display
- Software SPI is reliable for slow devices like XPT2046 (2MHz max)

**Implementation:**

- Removed all hardware SPI code for touch
- Implemented bit-banging SPI functions
- GPIO-level control of MOSI, MISO, SCLK, CS
- ~500kHz software SPI clock (plenty fast for XPT2046)

**Code Changes:**

```c
// espwin_bsp.h - NEW PINS
#define ESPWIN_PIN_TOUCH_MOSI 32  // Changed from 13
#define ESPWIN_PIN_TOUCH_CLK  25  // Changed from 14
#define ESPWIN_PIN_TOUCH_MISO 39  // Same

// espwin_display.c - Removed touch MISO
.miso_io_num = -1,  // Changed from bsp->touch_miso

// espwin_touch.c - Software SPI implementation
static void touch_spi_write_byte(uint8_t data) {
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(bsp->touch_clk, 0);
        gpio_set_level(bsp->touch_mosi, (data >> i) & 0x01);
        ets_delay_us(1);
        gpio_set_level(bsp->touch_clk, 1);
        ets_delay_us(1);
    }
}

static uint8_t touch_spi_read_byte(void) {
    uint8_t data = 0;
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(bsp->touch_clk, 0);
        ets_delay_us(1);
        gpio_set_level(bsp->touch_clk, 1);
        if (gpio_get_level(bsp->touch_miso)) {
            data |= (1 << i);
        }
        ets_delay_us(1);
    }
    return data;
}
```

**Expected Result:**

- Test read should return non-zero values (not 00 00 00 00)
- Touch coordinates should be valid when screen is touched

**Testing:**

- Build and flash firmware
- Check serial output for "Touch test read: X=XXXX, Y=XXXX"
- Values should be non-zero (e.g., 2048, 2048 or similar)

---

### Touch Issue Summary

**What Works:**

- ✅ Touch IRQ pin (36) configured correctly
- ✅ Touch CS pin (33) configured correctly
- ✅ Touch SPI device added to bus successfully
- ✅ SPI transactions complete without errors
- ✅ Display works perfectly on SPI2_HOST
- ✅ SD card works perfectly on SPI3_HOST

**What Doesn't Work:**

- ❌ Touch SPI read returns all zeros
- ❌ Touch coordinates always (0, 0)
- ❌ Touch not functional

**Possible Causes:**

1. **Hardware Wiring:** Touch controller may use different pins than configured

   - Reference firmware shows pins 32, 25, 39 (not sharing display bus)
   - May need dedicated SPI bus with different pins

2. **SPI Bus Sharing:** Sharing SPI bus between display and touch may not work

   - Display uses DMA, touch uses polling
   - May need mutex or different approach

3. **Touch Controller Power/Reset:** XPT2046 may need power-on sequence

   - Check if touch controller is powered
   - May need reset sequence

4. **Wrong Touch Controller:** May not be XPT2046
   - Verify actual touch controller IC
   - May need different driver

**Next Steps to Try:**

1. Verify hardware wiring - check actual pins used by touch controller
2. Use software SPI (bit-banging) for touch if hardware pins differ
3. Try `esp_lcd_touch_xpt2046` component from ESP-IDF component registry
4. Check touch controller power/reset requirements
5. Verify touch controller IC type (may not be XPT2046)

---

## SD Card Issues

### Issue: SD Card SPI Bus Conflict

**Status:** ✅ RESOLVED

**Symptoms:**

- SD card initialization failed
- Error: "SPI bus already initialized"
- Touch and SD card both trying to use SPI2_HOST

**Attempts:**

1. ✅ Changed SD card from SPI2_HOST to SPI3_HOST (VSPI)
2. ✅ Touch uses SPI2_HOST (sharing with display)
3. ✅ SD card uses SPI3_HOST (dedicated bus)

**Solution:**

- Separate SPI buses for SD card and touch
- SD card: SPI3_HOST (VSPI) - MOSI(23), SCLK(18), MISO(19), CS(5)
- Touch: SPI2_HOST (HSPI) - sharing with display

**Code Changes:**

```c
// espwin_bsp.c
bsp->sd_spi_host = SPI3_HOST;  // Changed from SPI2_HOST
bsp->touch_spi_host = SPI2_HOST;  // Sharing with display
```

---

### Issue: SD Card SPI1_HOST Error

**Status:** ✅ RESOLVED

**Symptoms:**

- SD card failed to initialize on SPI1_HOST
- Error: "SPI Master cannot attach to bus"
- Even with `CONFIG_SPI_FLASH_SHARE_SPI1_BUS=y`

**Attempts:**

1. ❌ Tried SPI1_HOST with `CONFIG_SPI_FLASH_SHARE_SPI1_BUS=y`
2. ✅ Changed to SPI3_HOST (VSPI) - dedicated bus

**Solution:**

- SPI1_HOST is used by flash and cannot be reliably shared
- Use SPI3_HOST (VSPI) for SD card

**Code Changes:**

```c
// espwin_bsp.c
bsp->sd_spi_host = SPI3_HOST;  // Changed from SPI1_HOST

// sdkconfig.defaults - REMOVED
// CONFIG_SPI_FLASH_SHARE_SPI1_BUS=y  // Not needed
```

---

### Issue: SD Card Mount Failed

**Status:** ✅ RESOLVED

**Symptoms:**

- SD card detected but mount failed
- Filesystem errors

**Attempts:**

1. ✅ Format SD card as FAT32 (not exFAT)
2. ✅ Created required directories: `/apps/`, `/system/`, `/data/`
3. ✅ Verified SD card compatibility

**Solution:**

- Format SD card as FAT32
- Create required directory structure
- Check serial output for mount errors

**Current Status:** ✅ SD card working perfectly on SPI3_HOST

---

## UI Issues

### Issue: Modal Not Closing

**Status:** ✅ RESOLVED

**Symptoms:**

- Welcome modal "OK" button not closing modal
- Callback executed but modal remained visible

**Attempts:**

1. ✅ Fixed callback execution order
2. ✅ Save callback before clearing it
3. ✅ Call callback after modal closes

**Solution:**

- Callback was being cleared before execution
- Need to save callback pointer before clearing

**Code Changes:**

```c
// espwin_ui_modal.c
static void ok_button_clicked(lv_event_t *e) {
    espwin_ui_modal_callback_t saved_callback = ok_callback;
    ok_callback = NULL;
    espwin_ui_modal_close();
    if (saved_callback) {
        saved_callback();
    }
}
```

---

### Issue: Wrong Button Colors

**Status:** ✅ RESOLVED

**Symptoms:**

- Modal buttons showing green instead of orange
- UI not using theme colors

**Attempts:**

1. ✅ Ensured all UI elements use explicit hex values
2. ✅ Applied theme colors from `espwin_ui_theme.h`
3. ✅ Set button colors explicitly

**Solution:**

- Use explicit color values from theme header
- Apply colors to all UI elements

**Code Changes:**

```c
// espwin_ui_theme.h
#define ESPWIN_COLOR_PRIMARY lv_color_hex(0xFF8C00)  // Dark Orange
#define ESPWIN_COLOR_BG      lv_color_hex(0x000000)  // Black
#define ESPWIN_COLOR_TEXT    lv_color_hex(0xFFFFFF)   // White
```

---

## Current Status

### ✅ Working Components

- **Build System:** ESP-IDF v5.5.2, CMake, Makefiles
- **Display:** ST7789 driver, LVGL integration, 320x240 landscape
- **SD Card:** FAT32 filesystem, SPI3_HOST, mount/unmount working
- **UI:** File explorer, modal dialogs, theme colors
- **App Runtime:** Basic initialization

### ❌ Not Working Components

- **Touch:** SPI transactions return zeros, touch not functional

### ⏳ TODO

- Fix touch controller
- Complete ELF loader integration
- Implement WiFi API
- Implement BLE API
- App launcher grid view

---

## Lessons Learned

1. **ESP32 SPI Buses:**

   - SPI1_HOST: Used by flash, avoid if possible
   - SPI2_HOST (HSPI): Can be shared between devices
   - SPI3_HOST (VSPI): Dedicated bus recommended for SD card
   - Only 2 usable SPI buses available

2. **Display Configuration:**

   - CYD 2USB uses ST7789 driver
   - 320x240 landscape orientation
   - Color inversion and orientation commands required
   - Backlight PWM needs `ledc_update_duty()` to activate

3. **LVGL Requirements:**

   - Must call `lv_timer_handler()` periodically
   - Requires `lv_tick_inc()` via timer
   - Color format needs `CONFIG_LV_COLOR_16_SWAP=y`

4. **SPI Bus Sharing:**

   - Can share SPI bus if using same MOSI/SCLK pins
   - Different MISO pins OK
   - ESP-IDF handles bus locking automatically
   - DMA and polling modes may conflict

5. **GPIO Limitations:**
   - GPIO 36 is input-only (no pull-up/down)
   - Some GPIOs have special functions
   - Check GPIO capabilities before use

---

## Reference Configurations

### Working CYD 2USB Configuration (from reference firmware)

```
Display: ST7789
- MOSI: 13
- SCLK: 14
- CS: 15
- DC: 2
- RST: -1 (not connected)
- BL: 21

Touch: XPT2046 (dedicated SPI)
- MOSI: 32
- MISO: 39
- SCLK: 25
- CS: 33
- IRQ: 36

SD Card: SPI
- MOSI: 23
- MISO: 19
- SCLK: 18
- CS: 5
```

**Note:** Reference firmware uses dedicated SPI for touch (pins 32, 25, 39), not sharing with display. This may be why our shared SPI approach doesn't work.

---

## Next Steps

1. **Touch Fix Priority:**

   - Verify actual hardware wiring
   - Try dedicated SPI bus with pins 32, 25, 39
   - Use `esp_lcd_touch_xpt2046` component if available
   - Check touch controller power/reset

2. **Code Cleanup:**

   - Remove debug logging from touch driver
   - Optimize SPI transactions
   - Add error recovery

3. **Testing:**
   - Test with different SD cards
   - Test with different display orientations
   - Verify all GPIO pins

---

_Last Updated: [Current Date]_
_ESP-IDF Version: v5.5.2_
_Board: CYD 2USB (ESP32-2432S028R)_
