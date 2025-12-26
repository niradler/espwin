# ESPWin: ESP32-CYD Application OS - Detailed Implementation Plan

## Executive Summary

ESPWin is a native C/C++ operating system for ESP32-CYD (2USB variant) that enables users to buy pre-flashed boards and download/run apps from SD card without reflashing. The OS itself uses ESP-IDF and LVGL for a polished UI, while apps are compiled as ELF binaries that can be dynamically loaded using Espressif's official `elf_loader` component.

**Key Features:**

- Pre-flashed OS on retail boards (user never touches firmware)
- Apps stored on SD card (drag & drop like files)
- Dynamic app loading without reboot
- Complete hardware abstraction (WiFi, Bluetooth, display, touch, GPIO)
- Professional LVGL-based UI
- App store/hub capability
- Robust error handling and recovery

---

## 1. ARCHITECTURE OVERVIEW

### 1.1 System Layers

```
┌─────────────────────────────────────────────────────┐
│              User Apps (.app.elf files)             │
│          (Stored on SD Card - User managed)         │
└─────────────────────────────────────────────────────┘
                         ↕
┌─────────────────────────────────────────────────────┐
│              App API & Symbol Table                 │
│        (Hardware abstraction for apps)              │
└─────────────────────────────────────────────────────┘
                         ↕
┌─────────────────────────────────────────────────────┐
│              ESPWin Core OS                         │
│  - App Launcher (LVGL UI)                           │
│  - ELF Loader & Runtime                             │
│  - Hardware Drivers                                 │
│  - Error Handler & Watchdog                         │
└─────────────────────────────────────────────────────┘
                         ↕
┌─────────────────────────────────────────────────────┐
│              ESP-IDF + FreeRTOS                     │
│      (WiFi, BLE, SD, Display drivers)               │
└─────────────────────────────────────────────────────┘
                         ↕
┌─────────────────────────────────────────────────────┐
│         ESP32-2432S028R (2USB variant)              │
│  ST7789 Display | XPT2046 Touch | SD Card           │
└─────────────────────────────────────────────────────┘
```

### 1.2 Key Design Decisions

**Why Native C/C++ OS:**

- Maximum performance and hardware control
- Direct access to ESP-IDF ecosystem
- Minimal memory overhead (critical for 520KB SRAM)
- Professional reliability for retail product

**Why ELF for Apps:**

- Native code performance (no interpretation)
- Espressif officially supports it (elf_loader component)
- Proven by Tactility project
- Standard binary format, mature tooling
- Can call OS functions via symbol table

**Why SD Card for Apps:**

- Users can manage apps without flashing tools
- Drag & drop from computer
- Easy app store download workflow
- Future expansion without firmware updates

---

## 2. CORE COMPONENTS

### 2.1 Bootloader & System Init

**Component:** `espwin_init`

**Responsibilities:**

- Initialize ESP-IDF (FreeRTOS, heap, peripherals)
- Mount SD card (FAT32 filesystem)
- Initialize LVGL and display driver (ST7789)
- Initialize touch driver (XPT2046)
- Setup watchdog timers
- Load system configuration from `/sdcard/system/config.json`
- Display boot splash screen
- Handle boot failure recovery (safe mode)

**Implementation Notes:**

```c
// Main initialization sequence
void app_main(void) {
    // 1. ESP-IDF init (done by framework)

    // 2. Setup hardware
    espwin_hw_init();           // GPIO, SPI buses, power
    espwin_display_init();       // ST7789 + LVGL
    espwin_touch_init();         // XPT2046 calibration
    espwin_sdcard_mount();       // FAT32 on VSPI

    // 3. Show boot screen
    espwin_ui_show_splash("ESPWin", VERSION);

    // 4. Check boot count for safe mode
    if (espwin_boot_check_failures() > 3) {
        espwin_safe_mode_enter();
    }

    // 5. Load system config
    espwin_config_load("/sdcard/system/config.json");

    // 6. Initialize WiFi/BLE (if enabled)
    if (config.wifi_enabled) espwin_wifi_init();
    if (config.ble_enabled) espwin_ble_init();

    // 7. Scan for apps on SD card
    espwin_apps_scan();

    // 8. Launch main UI
    espwin_launcher_start();

    // 9. Mark successful boot
    espwin_boot_mark_success();
}
```

**SD Card Structure:**

```
/sdcard/
├── system/
│   ├── config.json          # OS settings
│   ├── boot_count.dat       # Boot failure tracking
│   └── app_cache/           # App metadata cache
├── apps/
│   ├── calculator.app       # App package (ELF inside)
│   ├── wifi_scanner.app
│   ├── game_snake.app
│   └── ...
└── data/
    ├── calculator/          # App-specific data storage
    └── wifi_scanner/
```

---

### 2.2 App Launcher (Main UI)

**Component:** `espwin_launcher`

**UI Features:**

- Grid/list view of installed apps (with icons)
- App search/filter
- System status bar (WiFi, battery, time)
- Settings menu (WiFi config, display, about)
- App store browser (download .app files)
- Safe mode UI (minimal, OTA recovery)

**LVGL Layout:**

```
┌──────────────────────────────────┐
│  🔋 85%   📶 WiFi   🕐 14:32     │ Status bar
├──────────────────────────────────┤
│  📱 Apps                          │
│  ┌────┐ ┌────┐ ┌────┐ ┌────┐    │
│  │📟  │ │📶  │ │🎮  │ │⚙️  │    │
│  │Calc│ │WiFi│ │Game│ │Sett│    │
│  └────┘ └────┘ └────┘ └────┘    │
│  ┌────┐ ┌────┐ ┌────┐ ┌────┐    │ App grid
│  │📷  │ │🔦  │ │📂  │ │ +  │    │
│  │Cam │ │LED │ │File│ │More│    │
│  └────┘ └────┘ └────┘ └────┘    │
└──────────────────────────────────┘
```

**Implementation:**

- Use LVGL's `lv_obj_create()` for containers
- Custom widgets for app icons (LVGL images + labels)
- Touch event handlers for app launch
- Smooth transitions (lv_anim)
- Settings screens using LVGL dropdown/switch widgets

---

### 2.3 ELF Loader & App Runtime

**Component:** `espwin_app_runtime`

**Uses:** Espressif's official `elf_loader` component (https://components.espressif.com/components/espressif/elf_loader)

**App Lifecycle:**

```
┌─────────────┐
│ Launcher UI │
└──────┬──────┘
       │ User taps app icon
       ▼
┌─────────────────┐
│ Load .app file  │  Read from SD card
└──────┬──────────┘
       │
       ▼
┌─────────────────┐
│ Parse manifest  │  Check permissions, RAM needs
└──────┬──────────┘
       │
       ▼
┌─────────────────┐
│ ELF relocate    │  esp_elf_relocate() - link symbols
└──────┬──────────┘
       │
       ▼
┌─────────────────┐
│ Run app         │  esp_elf_request() - call main()
└──────┬──────────┘
       │
       ▼
┌─────────────────┐
│ App executes    │  Uses OS APIs via symbol table
└──────┬──────────┘
       │ App exits or crashes
       ▼
┌─────────────────┐
│ Cleanup & free  │  esp_elf_deinit()
└──────┬──────────┘
       │
       ▼
┌─────────────────┐
│ Return to       │
│ Launcher UI     │
└─────────────────┘
```

**Implementation:**

```c
typedef struct {
    char name[32];
    char version[16];
    uint32_t heap_required;
    bool needs_wifi;
    bool needs_ble;
    bool needs_display;
    char entry_point[32];  // Function name, default "app_main"
} espwin_app_manifest_t;

esp_err_t espwin_app_run(const char *app_path) {
    esp_elf_t elf;

    // 1. Read ELF from SD card
    uint8_t *elf_data = read_file_to_buffer(app_path);

    // 2. Parse manifest (embedded in ELF or separate JSON)
    espwin_app_manifest_t manifest;
    espwin_app_parse_manifest(elf_data, &manifest);

    // 3. Check resources available
    if (!espwin_check_resources(&manifest)) {
        espwin_ui_show_error("Insufficient resources");
        return ESP_FAIL;
    }

    // 4. Initialize ELF loader
    esp_elf_init(&elf);

    // 5. Relocate and link with OS symbols
    esp_err_t err = esp_elf_relocate(&elf, elf_data);
    if (err != ESP_OK) {
        espwin_ui_show_error("App load failed");
        return err;
    }

    // 6. Setup app environment
    espwin_app_setup_sandbox(&manifest);

    // 7. Run the app (blocking call)
    espwin_current_app = &elf;
    esp_elf_request(&elf, 0, NULL);  // Calls app_main()

    // 8. Cleanup
    esp_elf_deinit(&elf);
    free(elf_data);
    espwin_current_app = NULL;

    return ESP_OK;
}
```

---

### 2.4 Symbol Table & App API

**Component:** `espwin_api`

**Purpose:** Expose OS functions that apps can call

Apps are compiled separately and don't link against the OS at compile time. At runtime, the ELF loader resolves function calls using a symbol table. This is how apps call OS functions like `display_draw()`, `wifi_connect()`, etc.

**Symbol Table Generation:**
Use Espressif's `symbols.py` tool to generate the symbol table from the OS binary.

**Exported API Categories:**

#### Display API

```c
// espwin_api_display.h
void espwin_display_clear(uint32_t color);
void espwin_display_draw_pixel(int x, int y, uint32_t color);
void espwin_display_draw_rect(int x, int y, int w, int h, uint32_t color);
void espwin_display_draw_text(int x, int y, const char *text, uint32_t color);
void espwin_display_refresh(void);
lv_obj_t* espwin_display_get_screen(void);  // Give app LVGL access
```

#### Touch API

```c
// espwin_api_touch.h
typedef struct {
    int x;
    int y;
    bool pressed;
} espwin_touch_state_t;

bool espwin_touch_read(espwin_touch_state_t *state);
void espwin_touch_set_callback(void (*callback)(espwin_touch_state_t*));
```

#### WiFi API

```c
// espwin_api_wifi.h
esp_err_t espwin_wifi_connect(const char *ssid, const char *password);
esp_err_t espwin_wifi_disconnect(void);
bool espwin_wifi_is_connected(void);
esp_err_t espwin_wifi_scan(espwin_wifi_ap_t *aps, size_t *count);
esp_err_t espwin_wifi_get_ip(char *ip_str, size_t len);
```

#### Bluetooth API

```c
// espwin_api_ble.h
esp_err_t espwin_ble_start_scan(void (*callback)(espwin_ble_device_t*));
esp_err_t espwin_ble_stop_scan(void);
esp_err_t espwin_ble_connect(const char *addr);
```

#### Storage API

```c
// espwin_api_storage.h
FILE* espwin_storage_open(const char *path, const char *mode);
size_t espwin_storage_read(void *ptr, size_t size, size_t n, FILE *fp);
size_t espwin_storage_write(const void *ptr, size_t size, size_t n, FILE *fp);
void espwin_storage_close(FILE *fp);
bool espwin_storage_exists(const char *path);
```

#### System API

```c
// espwin_api_system.h
void espwin_system_exit(void);  // Return to launcher
void espwin_system_delay_ms(uint32_t ms);
uint32_t espwin_system_get_time_ms(void);
void espwin_system_log(const char *format, ...);
void espwin_system_show_toast(const char *message);
```

**Symbol Table File Generation:**

```bash
# Run after building OS firmware
python components/elf_loader/tool/symbols.py \
    -i build/espwin.elf \
    -t e \
    -o components/espwin_api/espwin_symbol.c
```

This generates a C file with all exported symbols that the ELF loader uses.

---

### 2.5 App Package Format

**File Extension:** `.app`

**Structure:** ZIP archive containing:

```
calculator.app (ZIP file)
├── app.elf              # Compiled ELF binary
├── manifest.json        # App metadata
├── icon.png             # 64x64 icon
├── screenshots/         # Optional
│   ├── screen1.png
│   └── screen2.png
└── README.txt           # Optional description
```

**manifest.json:**

```json
{
  "name": "Calculator",
  "version": "1.0.0",
  "author": "Your Name",
  "description": "Simple calculator app",
  "entry_point": "app_main",
  "resources": {
    "heap_kb": 32,
    "needs_display": true,
    "needs_touch": true,
    "needs_wifi": false,
    "needs_ble": false,
    "needs_storage": true
  },
  "permissions": ["display", "touch", "storage"]
}
```

**Installation Flow:**

1. User downloads `calculator.app` to SD card (via USB or WiFi)
2. Place in `/sdcard/apps/` directory
3. OS scans on boot or refresh
4. Extract manifest, cache metadata
5. App appears in launcher

---

### 2.6 Error Handling & Watchdog

**Component:** `espwin_watchdog`

**Critical for User Experience:** Apps can crash, but OS must never crash.

**Strategies:**

#### Task Watchdog

```c
void espwin_app_run_with_watchdog(esp_elf_t *elf) {
    // Create watchdog task that checks app is alive
    TaskHandle_t app_task = xTaskGetCurrentTaskHandle();

    // Setup app timeout (e.g., 30 seconds without feeding)
    esp_task_wdt_add(app_task);
    esp_task_wdt_reset();

    // Run app in separate task with error handling
    if (xTaskCreate(espwin_app_task_wrapper, "app", 8192, elf, 5, NULL) != pdPASS) {
        espwin_ui_show_error("Failed to start app");
        return;
    }
}

void espwin_app_task_wrapper(void *params) {
    esp_elf_t *elf = (esp_elf_t*)params;

    // Register panic handler
    esp_register_shutdown_handler(espwin_app_crash_handler);

    // Run app with setjmp/longjmp error boundary
    if (setjmp(espwin_error_jump_buf) == 0) {
        esp_elf_request(elf, 0, NULL);
    } else {
        ESP_LOGE(TAG, "App crashed!");
    }

    // Cleanup
    espwin_app_cleanup();
    espwin_launcher_return();
}
```

#### Memory Protection

- Allocate app heap from a dedicated region
- Use heap poisoning to detect overflows
- Catch allocation failures gracefully

#### Boot Failure Detection

```c
// Track consecutive failed boots
void espwin_boot_check_failures(void) {
    uint8_t count;
    nvs_handle_t nvs;

    nvs_open("espwin", NVS_READWRITE, &nvs);
    nvs_get_u8(nvs, "boot_fail_count", &count);

    if (count >= 3) {
        // Enter safe mode
        espwin_safe_mode_enter();
    } else {
        // Increment and start watchdog
        nvs_set_u8(nvs, "boot_fail_count", count + 1);

        // Start 30s watchdog - must mark success before timeout
        esp_task_wdt_init(30, true);
    }
}

void espwin_boot_mark_success(void) {
    // App launcher loaded successfully, reset counter
    nvs_handle_t nvs;
    nvs_open("espwin", NVS_READWRITE, &nvs);
    nvs_set_u8(nvs, "boot_fail_count", 0);
    nvs_commit(nvs);
}
```

#### Safe Mode

- Minimal UI (no apps loaded)
- OTA update capability
- Factory reset option
- Config file editor
- Triggered by: 3 consecutive boot failures, holding boot button

---

## 3. HARDWARE ABSTRACTION LAYER

### 3.1 Board Support Package (BSP)

**Component:** `espwin_bsp_cyd2usb`

**Purpose:** Abstract hardware differences between CYD variants

Even within "CYD 2USB" there can be variations (resistive vs capacitive touch, component revisions, etc.)

**Structure:**

```c
// espwin_bsp.h
typedef struct {
    // Display
    uint8_t display_type;      // ST7789, ILI9341, etc.
    uint16_t display_width;
    uint16_t display_height;
    gpio_num_t display_cs;
    gpio_num_t display_dc;
    gpio_num_t display_rst;
    gpio_num_t display_bl;

    // Touch
    uint8_t touch_type;        // XPT2046, CST820, GT911, etc.
    gpio_num_t touch_cs;
    gpio_num_t touch_irq;

    // SD Card
    gpio_num_t sd_cs;
    gpio_num_t sd_miso;
    gpio_num_t sd_mosi;
    gpio_num_t sd_clk;

    // LEDs
    gpio_num_t led_pin;

    // Available GPIOs for apps
    gpio_num_t gpio_available[4];
} espwin_bsp_config_t;

const espwin_bsp_config_t* espwin_bsp_get_config(void);
```

**Variant Detection:**

- Use board-specific #defines at compile time
- Store variant in NVS on first boot
- Auto-detect where possible (e.g., touch controller I2C ID)

---

### 3.2 Display Driver

**Component:** `espwin_display`

**For CYD 2USB:** ST7789 controller, 240x320 resolution

**Implementation:**

- Use `esp_lcd` component from ESP-IDF
- Integrate with LVGL via display buffer
- Backlight PWM control (brightness)
- Rotation support (portrait/landscape)

```c
void espwin_display_init(void) {
    // Configure SPI bus
    spi_bus_config_t buscfg = {
        .mosi_io_num = PIN_NUM_MOSI,
        .sclk_io_num = PIN_NUM_SCLK,
        .max_transfer_sz = PARALLEL_LINES * 320 * 2 + 8
    };
    spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO);

    // ST7789 panel
    esp_lcd_panel_handle_t panel_handle = NULL;
    esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle);

    // Initialize LVGL
    lv_init();
    lv_disp_draw_buf_init(&disp_buf, buf1, buf2, BUF_SIZE);
    lv_disp_drv_init(&disp_drv);
    disp_drv.flush_cb = espwin_display_flush;
    disp_drv.draw_buf = &disp_buf;
    lv_disp_drv_register(&disp_drv);
}
```

---

### 3.3 Touch Driver

**Component:** `espwin_touch`

**For CYD 2USB:** XPT2046 resistive touch controller

**Implementation:**

```c
void espwin_touch_init(void) {
    // XPT2046 uses same SPI bus as display, different CS
    xpt2046_init(TOUCH_CS_PIN, TOUCH_IRQ_PIN);

    // Register with LVGL
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = espwin_touch_read_cb;
    lv_indev_drv_register(&indev_drv);
}

void espwin_touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
    int16_t x, y;
    bool pressed = xpt2046_read(&x, &y);

    if (pressed) {
        data->point.x = x;
        data->point.y = y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}
```

**Calibration:**

- Store calibration data in NVS
- Calibration UI on first boot or in settings
- 4-point or 5-point calibration

---

### 3.4 SD Card & Filesystem

**Component:** `espwin_sdcard`

**Filesystem:** FAT32 (for PC compatibility)

**Implementation:**

```c
esp_err_t espwin_sdcard_mount(void) {
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 10,
        .allocation_unit_size = 16 * 1024
    };

    sdmmc_card_t *card;
    const char mount_point[] = "/sdcard";

    // SD card via SPI
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = SD_CS_PIN;
    slot_config.host_id = host.slot;

    esp_err_t ret = esp_vfs_fat_sdspi_mount(
        mount_point, &host, &slot_config, &mount_config, &card
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SD card mount failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // Print card info
    sdmmc_card_print_info(stdout, card);

    return ESP_OK;
}
```

**Directory Structure Creation:**

```c
void espwin_sdcard_setup_dirs(void) {
    struct stat st;

    // Create directory structure if not exists
    if (stat("/sdcard/system", &st) != 0) {
        mkdir("/sdcard/system", 0775);
    }
    if (stat("/sdcard/apps", &st) != 0) {
        mkdir("/sdcard/apps", 0775);
    }
    if (stat("/sdcard/data", &st) != 0) {
        mkdir("/sdcard/data", 0775);
    }
}
```

---

### 3.5 WiFi Management

**Component:** `espwin_wifi`

**Features:**

- Station mode (connect to AP)
- Scan for networks
- Store credentials in NVS (encrypted)
- Automatic reconnection
- WiFi config UI in launcher

**Implementation:**

```c
esp_err_t espwin_wifi_init(void) {
    // Initialize WiFi stack
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    // Register event handlers
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                &espwin_wifi_event_handler, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                &espwin_wifi_event_handler, NULL);

    return ESP_OK;
}

esp_err_t espwin_wifi_connect(const char *ssid, const char *password) {
    wifi_config_t wifi_config = {0};
    strlcpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid));
    strlcpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password));

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(ESP_IF_WIFI_STA, &wifi_config);
    esp_wifi_start();
    esp_wifi_connect();

    return ESP_OK;
}
```

---

### 3.6 Bluetooth/BLE Management

**Component:** `espwin_ble`

**Features:**

- BLE scanning (find devices)
- BLE GATT client (connect to devices)
- Classic Bluetooth (for older devices)
- Expose simple API to apps

**Note:** Bluetooth consumes ~50-70KB RAM, so make it optional

---

## 4. APP DEVELOPMENT WORKFLOW

### 4.1 App Developer Experience

**Goal:** Make it easy for developers to create apps for ESPWin

**App Template Repository:**

```
espwin-app-template/
├── CMakeLists.txt           # CMake build for ELF
├── main/
│   ├── app_main.c           # Entry point
│   └── CMakeLists.txt
├── include/
│   └── espwin_api.h         # OS API headers
├── manifest.json            # App metadata
├── icon.png
├── README.md                # How to build
└── .github/
    └── workflows/
        └── build.yml        # Auto-build on push
```

**Example App (Hello World):**

```c
// app_main.c
#include "espwin_api.h"

void app_main(void) {
    // Get LVGL screen
    lv_obj_t *screen = espwin_display_get_screen();

    // Create label
    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text(label, "Hello from ESPWin!");
    lv_obj_center(label);

    // Create button to exit
    lv_obj_t *btn = lv_btn_create(screen);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "Back");

    // Button callback
    lv_obj_add_event_cb(btn, back_button_clicked, LV_EVENT_CLICKED, NULL);

    // Main loop (keep app alive until user exits)
    while (!should_exit) {
        espwin_system_delay_ms(100);
    }

    espwin_system_exit();
}

void back_button_clicked(lv_event_t *e) {
    should_exit = true;
}
```

**Build Process:**

```bash
# Clone template
git clone https://github.com/yourorg/espwin-app-template.git my-app
cd my-app

# Configure for CYD 2USB
idf.py set-target esp32

# Build as ELF
idf.py elf

# Package as .app
python tools/package_app.py \
    --elf build/my-app.app.elf \
    --manifest manifest.json \
    --icon icon.png \
    --output my-app.app

# Copy to SD card
cp my-app.app /media/sdcard/apps/
```

**App Store Distribution:**

- Developers upload .app files to repository
- GitHub releases or dedicated server
- Launcher has built-in app store browser
- Download directly to SD card over WiFi

---

### 4.2 SDK & Documentation

**ESPWin SDK Components:**

1. **espwin_api.h** - Complete API reference (commented)
2. **Example apps** - Calculator, WiFi scanner, LED control, game
3. **Build tools** - Scripts to package .app files
4. **Documentation site** - Hosted docs with tutorials
5. **VSCode extension** - Optional, syntax highlighting, snippets

**API Documentation:**
Generate with Doxygen from header comments:

````c
/**
 * @brief Connect to WiFi access point
 *
 * This function initiates a connection to the specified WiFi network.
 * The connection process is asynchronous; use espwin_wifi_is_connected()
 * to check status.
 *
 * @param ssid WiFi network name (max 32 chars)
 * @param password WiFi password (max 64 chars)
 * @return ESP_OK on success, ESP_FAIL if WiFi not initialized
 *
 * @note This function stores credentials in NVS for auto-reconnect
 *
 * @example
 * ```c
 * esp_err_t ret = espwin_wifi_connect("MyNetwork", "password123");
 * if (ret == ESP_OK) {
 *     espwin_system_show_toast("Connecting to WiFi...");
 * }
 * ```
 */
esp_err_t espwin_wifi_connect(const char *ssid, const char *password);
````

---

## 5. USER EXPERIENCE

### 5.1 Out-of-Box Experience

**User Journey:**

1. **Purchase board** - Pre-flashed with ESPWin at factory
2. **First boot** - Welcome screen, setup wizard
3. **Configure WiFi** - (Optional) Connect to network
4. **Calibrate touch** - If needed for accurate input
5. **Insert SD card** - (Optional) Or use later
6. **Launch app store** - Browse and download apps
7. **Run apps** - Tap icon to launch

**Setup Wizard UI:**

```
┌──────────────────────────────────┐
│   Welcome to ESPWin! 🎉          │
│                                   │
│   Follow these steps to get      │
│   started:                        │
│                                   │
│   1. Calibrate touch screen      │
│   2. Connect to WiFi (optional)  │
│   3. Insert SD card              │
│   4. Download apps from store    │
│                                   │
│   [ Skip Setup ]  [ Continue > ] │
└──────────────────────────────────┘
```

---

### 5.2 Settings Menu

**Accessible from launcher:**

```
Settings
├── WiFi
│   ├── Scan networks
│   ├── Saved networks
│   └── Enable/disable
├── Display
│   ├── Brightness
│   ├── Rotation
│   └── Sleep timeout
├── Apps
│   ├── Installed apps
│   ├── Storage usage
│   └── Uninstall apps
├── System
│   ├── About ESPWin
│   ├── Check for updates
│   ├── Factory reset
│   └── Safe mode
└── Developer
    ├── Enable logging
    ├── Show FPS
    └── Debug info
```

---

### 5.3 App Store

**Built-in app browser:**

**Features:**

- Browse app categories (Games, Tools, Utilities, etc.)
- Search apps
- View app details (screenshots, description, version)
- One-tap install/update
- User ratings/reviews (if server-backed)

**Implementation:**

```c
// Simple JSON API from server
// GET https://appstore.espwin.com/api/apps
// Returns:
[
  {
    "id": "calculator",
    "name": "Calculator",
    "version": "1.2.0",
    "author": "John Doe",
    "description": "A simple calculator",
    "icon_url": "https://.../icon.png",
    "download_url": "https://.../calculator.app",
    "size_kb": 45,
    "category": "Tools",
    "rating": 4.5
  },
  ...
]
```

**Download Flow:**

1. User browses app store in launcher
2. Taps "Install" on an app
3. Downloads .app file over HTTP to /sdcard/apps/
4. Shows progress bar
5. Verifies checksum
6. Refreshes app list
7. Done - app ready to launch

---

## 6. ADVANCED FEATURES

### 6.1 Over-The-Air (OTA) Updates

**For OS firmware updates:**

- Store updates in separate flash partition (OTA_0, OTA_1)
- Download new firmware from server
- Verify signature (prevent malicious updates)
- Flash to inactive partition
- Reboot and test
- Rollback if boot fails

**Implementation:**

```c
esp_err_t espwin_ota_update(const char *url) {
    esp_http_client_config_t config = {
        .url = url,
    };

    esp_err_t ret = esp_https_ota(&config);
    if (ret == ESP_OK) {
        espwin_ui_show_toast("Update complete! Rebooting...");
        vTaskDelay(pdMS_TO_TICKS(2000));
        esp_restart();
    }

    return ret;
}
```

**OTA for Apps:**

- Much simpler - just download new .app file
- Replace old version in /sdcard/apps/
- No reboot needed

---

### 6.2 Background Services

**Problem:** Apps exit when user returns to launcher. How to keep WiFi connected? How to run background tasks?

**Solution:** System services separate from apps

**Services:**

- `wifi_service` - Maintains WiFi connection
- `ble_service` - Handles BLE operations
- `notification_service` - Shows toasts/alerts
- `file_sync_service` - Auto-backup to cloud (future)

**Implementation:**

- Services are FreeRTOS tasks started by OS
- Run independently of apps
- Apps interact via API calls

---

### 6.3 Inter-App Communication (Future)

**Use case:** App A wants to share data with App B

**Options:**

1. **Shared files** - Write to /sdcard/data/shared/
2. **Intent system** - Like Android intents
   - App A launches App B with data
   - App B processes and returns result

**Example:**

```c
// App A (camera app) wants to edit photo
espwin_intent_t intent;
intent.action = "edit_image";
intent.data = "/sdcard/data/camera/photo.jpg";
espwin_system_launch_intent(&intent);

// OS finds app that handles "edit_image" and launches it
```

---

### 6.4 Power Management

**Battery-powered devices need efficient power usage**

**Strategies:**

- Display auto-sleep after inactivity
- WiFi sleep mode when not in use
- CPU frequency scaling (lower freq when idle)
- Deep sleep mode (user-triggered)

**Implementation:**

```c
void espwin_power_init(void) {
    // Configure auto-sleep
    gpio_wakeup_enable(TOUCH_IRQ_PIN, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();

    // Display timeout
    lv_disp_set_inactive_time(espwin_display, 60000);  // 60s
}

void espwin_power_sleep(void) {
    // Turn off display
    gpio_set_level(DISPLAY_BL_PIN, 0);

    // Enter light sleep
    esp_light_sleep_start();

    // Wake up (touch interrupt)
    gpio_set_level(DISPLAY_BL_PIN, 1);
}
```

---

## 7. TESTING & QUALITY ASSURANCE

### 7.1 Testing Strategy

**Unit Tests:**

- Test individual components (WiFi, display, SD card)
- Use ESP-IDF's Unity test framework
- Run on device, not just simulator

**Integration Tests:**

- Test ELF loading with sample apps
- Test app crashes and recovery
- Test SD card mount/unmount
- Test OTA updates

**User Acceptance Tests:**

- Real users test pre-release builds
- Track crash reports, performance issues
- Iterate based on feedback

---

### 7.2 Debug Tools

**Serial Logging:**

- Verbose logs during development
- User-facing logs in Settings > Developer

**Crash Reports:**

- Capture stack traces on crash
- Store in /sdcard/system/crash_logs/
- Upload to server (with user consent)

**Performance Monitoring:**

- FPS counter (display refresh rate)
- Heap usage graph
- Task CPU usage

---

## 8. BUILD & DEPLOYMENT

### 8.1 Build System

**Based on ESP-IDF + CMake**

**Project Structure:**

```
espwin/
├── CMakeLists.txt
├── sdkconfig.defaults          # Default config for CYD 2USB
├── main/
│   ├── main.c                  # Entry point (app_main)
│   └── CMakeLists.txt
├── components/
│   ├── espwin_init/
│   ├── espwin_launcher/
│   ├── espwin_display/
│   ├── espwin_touch/
│   ├── espwin_sdcard/
│   ├── espwin_wifi/
│   ├── espwin_ble/
│   ├── espwin_api/
│   ├── espwin_app_runtime/
│   └── espwin_bsp_cyd2usb/
├── tools/
│   ├── package_app.py          # Package apps as .app
│   └── flash_cyd.sh            # Flash to CYD board
├── docs/
│   └── API.md
└── README.md
```

**Build Commands:**

```bash
# Setup environment
. $IDF_PATH/export.sh

# Configure for ESP32
idf.py set-target esp32

# Configure options (menuconfig)
idf.py menuconfig

# Build
idf.py build

# Flash to board
idf.py -p /dev/ttyUSB0 flash

# Monitor serial output
idf.py -p /dev/ttyUSB0 monitor
```

---

### 8.2 Factory Programming

**For pre-flashing retail boards:**

**Options:**

1. **Flash at factory** - Program firmware before shipping
2. **Web flasher** - Users flash via web (ESP Web Tools)
3. **SD card bootloader** - Flash from SD card (advanced)

**Factory Flash Process:**

```bash
# Generate binary for factory
idf.py build
esptool.py --chip esp32 merge_bin \
    -o espwin_factory.bin \
    --flash_mode dio \
    --flash_size 4MB \
    0x1000 build/bootloader/bootloader.bin \
    0x8000 build/partition_table/partition-table.bin \
    0x10000 build/espwin.bin

# Flash to multiple boards (production)
esptool.py -p /dev/ttyUSB0 write_flash 0x0 espwin_factory.bin
```

---

### 8.3 Release Process

**Versioning:** Semantic versioning (v1.2.3)

**Release Checklist:**

- [ ] All tests pass
- [ ] Documentation updated
- [ ] Changelog written
- [ ] Pre-release testing (beta users)
- [ ] Build release binary
- [ ] Upload to GitHub releases
- [ ] Update OTA server
- [ ] Announce on website/social media

---

## 9. IMPLEMENTATION PHASES

### Phase 1: Foundation (4-6 weeks)

**Goal:** Basic OS boots and shows UI

- [ ] Setup ESP-IDF project structure
- [ ] Board support package (BSP) for CYD 2USB
- [ ] Display driver (ST7789) + LVGL integration
- [ ] Touch driver (XPT2046) + calibration
- [ ] SD card mount + filesystem
- [ ] Basic launcher UI (grid of dummy apps)
- [ ] Boot splash screen

**Deliverable:** OS boots, shows launcher, can browse SD card

---

### Phase 2: ELF Loading (3-4 weeks)

**Goal:** Can load and run simple apps

- [ ] Integrate Espressif elf_loader component
- [ ] App manifest parser (.app format)
- [ ] Symbol table generation (OS API)
- [ ] Basic API: display, touch, system
- [ ] Hello World sample app
- [ ] Error handling for app crashes

**Deliverable:** Can load Hello World app from SD card and run it

---

### Phase 3: Hardware APIs (4-5 weeks)

**Goal:** Apps can use WiFi, BLE, storage

- [ ] WiFi API (connect, scan, status)
- [ ] BLE API (scan, connect)
- [ ] Storage API (file read/write)
- [ ] GPIO API (for external hardware)
- [ ] Example apps (WiFi scanner, LED blink, file browser)

**Deliverable:** Apps can access all hardware features

---

### Phase 4: User Experience (3-4 weeks)

**Goal:** Polished launcher and settings

- [ ] Launcher UI redesign (smooth animations)
- [ ] Settings menu (WiFi config, display, apps)
- [ ] App install/uninstall UI
- [ ] Watchdog and error recovery
- [ ] Safe mode
- [ ] Boot setup wizard

**Deliverable:** User-friendly OS ready for beta testing

---

### Phase 5: App Ecosystem (2-3 weeks)

**Goal:** Tools for app developers

- [ ] App template repository
- [ ] API documentation (Doxygen)
- [ ] Build tools (package_app.py)
- [ ] Sample apps (calculator, games, etc.)
- [ ] Developer guide

**Deliverable:** Developers can create and share apps

---

### Phase 6: App Store (3-4 weeks)

**Goal:** Built-in app distribution

- [ ] App store UI in launcher
- [ ] HTTP client for downloads
- [ ] JSON API for app metadata
- [ ] Install/update mechanism
- [ ] Simple backend server (Node.js or Python)

**Deliverable:** Users can discover and install apps

---

### Phase 7: Polish & Release (2-3 weeks)

**Goal:** Production-ready v1.0

- [ ] OTA update system
- [ ] Performance optimization
- [ ] Bug fixes from beta testing
- [ ] Final documentation
- [ ] Factory flash scripts
- [ ] Marketing materials

**Deliverable:** ESPWin v1.0 release

---

## 10. TECHNICAL CONSIDERATIONS

### 10.1 Memory Management

**Challenge:** ESP32-2432S028R has only 520KB SRAM

**Strategy:**

- OS uses ~150-200KB (display buffer, LVGL, drivers)
- Leaves ~200-300KB for apps
- Apps must declare heap requirements in manifest
- Reject apps that need more RAM than available
- Use PSRAM if available on other boards

**Heap Allocation:**

```c
void espwin_app_setup_sandbox(espwin_app_manifest_t *manifest) {
    // Allocate dedicated heap for app
    size_t heap_size = manifest->heap_required * 1024;
    void *app_heap = heap_caps_malloc(heap_size, MALLOC_CAP_8BIT);

    // Set heap limits (prevents overflow)
    heap_caps_register_failed_alloc_callback(espwin_app_oom_handler);
}
```

---

### 10.2 Performance Optimization

**Display Rendering:**

- Use DMA for SPI transfers
- Double buffering (LVGL)
- Limit LVGL complexity (don't overload with widgets)
- Target 30 FPS minimum

**App Loading:**

- Cache app metadata to avoid repeated SD reads
- Lazy load assets (don't load everything at once)
- Pre-load frequently used apps

---

### 10.3 Security

**Concerns:**

- Malicious apps (buffer overflow, crash OS)
- WiFi password theft
- SD card tampering

**Mitigations:**

- App sandboxing (limited API access)
- Encrypt WiFi passwords in NVS
- Verify app signatures (future)
- Permissions system (manifest declares needs)

**Not a Priority for v1.0:** Full security is complex. Start with basic safety, add more in future versions.

---

### 10.4 Cross-Platform Compatibility

**Problem:** Different CYD variants (2USB, 3.5", non-USB, etc.)

**Solution:**

- Board Support Package (BSP) abstraction
- Compile-time board selection
- Apps should be board-agnostic (use OS APIs)
- Provide multiple firmware builds for different boards

**Example:**

```bash
# Build for CYD 2USB
idf.py -DBOARD=CYD_2USB build

# Build for CYD 3.5"
idf.py -DBOARD=CYD_35 build
```

---

## 11. COMPARISON WITH SIMILAR PROJECTS

### Tactility OS

**Similarities:**

- ELF-based app loading
- LVGL UI
- SD card apps

**Differences:**

- ESPWin focuses on CYD boards initially
- Simpler API (easier for beginners)
- Built-in app store
- More emphasis on retail/consumer experience

**Learn From:**

- Their ELF loader implementation
- App manifest design
- Error handling patterns

---

### Bruce Firmware

**Similarities:**

- CYD-focused
- Multi-tool functionality

**Differences:**

- Bruce is monolithic (all features compiled in)
- ESPWin is modular (apps separate)
- Bruce focuses on hacking/security tools
- ESPWin is general-purpose

**Learn From:**

- CYD hardware integration
- UI/UX patterns for small screens

---

### MicroHydra (MicroPython)

**Similarities:**

- App switching
- SD card storage

**Differences:**

- MicroHydra uses Python (interpreted)
- ESPWin uses native code (faster)
- MicroHydra reset-based switching
- ESPWin true multitasking (future)

**Learn From:**

- Simple app switching model
- User experience design

---

## 12. FUTURE ROADMAP

### v1.1 - Enhanced Apps

- More built-in apps (music player, photo viewer)
- Game engine for easier game development
- Widget system (home screen widgets)

### v1.2 - Advanced Features

- Multi-tasking (background apps)
- Notification system
- Inter-app communication (intents)

### v1.3 - Hardware Expansion

- Support more boards (M5Stack, LilyGo T-Deck, etc.)
- USB HID support (keyboard/mouse)
- Camera module support

### v2.0 - Platform Maturity

- Cloud sync (backup apps/data)
- Developer portal (app reviews, analytics)
- Enterprise features (MDM, app signing)

---

## 13. SUCCESS METRICS

### Technical Metrics

- Boot time < 3 seconds
- App launch time < 1 second
- UI responsiveness > 30 FPS
- Crash rate < 0.1% per session
- OTA update success rate > 99%

### User Metrics

- Active users (boards sold)
- Apps downloaded per user
- App retention rate
- User satisfaction score

### Developer Metrics

- Number of third-party apps
- Developer onboarding time
- API documentation completeness

---

## 14. RISKS & MITIGATION

### Risk 1: Memory Constraints

**Risk:** Apps too large for 520KB RAM
**Mitigation:**

- Set strict app size limits
- Optimize OS memory usage
- Support PSRAM boards
- Provide memory profiling tools

### Risk 2: App Quality

**Risk:** Buggy third-party apps crash OS
**Mitigation:**

- Robust error handling
- Sandboxing and watchdogs
- App review process
- User ratings/reports

### Risk 3: Hardware Variability

**Risk:** CYD variants have different components
**Mitigation:**

- Board support package (BSP) abstraction
- Auto-detection where possible
- Clear documentation for variants
- Support limited boards initially

### Risk 4: Low Adoption

**Risk:** Developers don't make apps
**Mitigation:**

- Make development easy (templates, docs)
- Build cool example apps
- Community engagement (Discord, forums)
- Bounties for popular apps

---

## 15. CONCLUSION

ESPWin is an ambitious but achievable project to create a user-friendly, app-based operating system for ESP32-CYD boards. By leveraging proven technologies (ESP-IDF, LVGL, ELF loading) and focusing on excellent user and developer experience, ESPWin can become a popular platform for ESP32 hobbyists and makers.

**Next Steps:**

1. Set up development environment
2. Implement Phase 1 (Foundation)
3. Test with CYD 2USB board
4. Gather feedback from early adopters
5. Iterate and improve

**Core Philosophy:**

- User experience first (easy to use, reliable)
- Developer friendly (simple APIs, great docs)
- Open and extensible (community-driven apps)
- Professional quality (not just a hobby project)

Let's build ESPWin and bring app ecosystem to ESP32! 🚀
