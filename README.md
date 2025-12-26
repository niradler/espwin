# ESPWin - ESP32 Operating System

![Version](https://img.shields.io/badge/version-0.1.0-blue)
![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v5.0+-green)

ESPWin is a native C/C++ operating system for ESP32-CYD (Cheap Yellow Display) boards that enables dynamic app loading from SD card without reflashing firmware.

## Features

- **Dynamic App Loading**: Run ELF apps from SD card
- **File Explorer UI**: Navigate and manage files with LVGL-based UI
- **Hardware Abstraction**: Clean API for display, touch, WiFi, BLE, and storage
- **No Reflashing**: Download and run apps without touching firmware
- **Extensible**: Easy to develop new apps with provided SDK

## Hardware Support

**Primary Target**: ESP32-2432S028R (CYD 2USB variant)

- Display: ST7789 240x320 TFT
- Touch: XPT2046 Resistive
- Storage: SD Card via SPI
- MCU: ESP32 with 520KB SRAM

## Quick Start

### Prerequisites

- ESP-IDF v5.0 or later
- Python 3.7+
- Make (for Makefile usage)

### Setup Environment

```bash
. $IDF_PATH/export.sh
cd espwin
```

### Build the OS

**Using Makefile (Recommended):**

```bash
make help           # Show all commands
make build          # Build firmware
make flash PORT=COM3
make monitor        # View serial output
```

**Or all in one:**

```bash
make all PORT=COM3  # Build and flash
```

**Using idf.py directly:**

```bash
idf.py set-target esp32
idf.py build
idf.py -p COM3 flash monitor
```

### Build Sample App

**Using Makefile:**

```bash
make app APP=hello_world_app
```

**Or from app directory:**

```bash
cd examples/hello_world_app
make all
make install SDCARD_PATH=/media/sdcard
```

**Using build script:**

```bash
cd examples/hello_world_app
../../tools/build_app.sh .
cp hello_world_app.app /path/to/sdcard/apps/
```

## Makefile Commands

### Root Directory Commands

| Command                | Description                 |
| ---------------------- | --------------------------- |
| `make help`            | Show all available commands |
| `make build`           | Build the OS firmware       |
| `make flash PORT=COM3` | Flash firmware to device    |
| `make monitor`         | Open serial monitor         |
| `make all`             | Build and flash             |
| `make clean`           | Clean build files           |
| `make menuconfig`      | ESP-IDF configuration       |
| `make size`            | Analyze binary size         |
| `make app APP=name`    | Build specific app          |
| `make apps`            | Build all example apps      |

### App Directory Commands

Navigate to `examples/hello_world_app/`:

| Command                          | Description       |
| -------------------------------- | ----------------- |
| `make build`                     | Build app ELF     |
| `make package`                   | Package as .app   |
| `make all`                       | Build and package |
| `make install SDCARD_PATH=/path` | Copy to SD card   |
| `make clean`                     | Clean app files   |

### Variables

- `PORT` - Serial port (default: COM3)
- `BAUD` - Baud rate (default: 115200)
- `SDCARD_PATH` - SD card mount point for installation

### Examples

```bash
# Build and flash OS
make all PORT=/dev/ttyUSB0

# Build app and install
cd examples/hello_world_app
make all
make install SDCARD_PATH=/media/sdcard

# Build all apps
make apps

# Clean and rebuild
make clean && make build
```

## Project Structure

```
espwin/
├── Makefile                    # Root build commands
├── components/
│   ├── espwin_bsp/            # Board Support Package
│   ├── espwin_display/        # ST7789 + LVGL driver
│   ├── espwin_touch/          # XPT2046 touch driver
│   ├── espwin_sdcard/         # SD card filesystem
│   ├── espwin_ui/             # UI (file explorer)
│   ├── espwin_app_runtime/    # ELF loader runtime
│   ├── espwin_api/            # App SDK API
│   └── espwin_wifi/espwin_ble/ # WiFi/BLE
├── examples/
│   └── hello_world_app/       # Sample ELF app
│       └── Makefile           # App build commands
├── tools/
│   ├── build_app.sh
│   └── package_app.py
└── main/main.c                # OS entry point
```

## SD Card Structure

```
/sdcard/
├── system/          # OS configuration
├── apps/            # Installable .app files (copy here)
└── data/            # App-specific data
```

## App Development

Create apps using the hello_world_app as template:

```bash
cp -r examples/hello_world_app examples/my_app
cd examples/my_app
# Edit manifest.json and main/my_app.c
make all
```

Apps use the ESPWin API:

```c
#include "espwin_api.h"

void app_main(void) {
    lv_obj_t *screen = espwin_display_get_screen();

    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text(label, "Hello ESPWin!");
    lv_obj_center(label);

    while (!should_exit) {
        espwin_system_delay_ms(100);
    }

    espwin_system_exit();
}
```

## API Reference

### Display API

- `lv_obj_t* espwin_display_get_screen()` - Get LVGL screen
- `void espwin_display_clear(uint32_t color)` - Clear screen

### System API

- `void espwin_system_exit()` - Return to file explorer
- `void espwin_system_delay_ms(uint32_t ms)` - Delay
- `uint32_t espwin_system_get_time_ms()` - Get time
- `void espwin_system_log(const char *fmt, ...)` - Log message

## Architecture

```
User Apps (.elf)
     ↓
App API & Symbol Table
     ↓
ESPWin Core OS (File Explorer, ELF Loader, Drivers)
     ↓
ESP-IDF + FreeRTOS
     ↓
ESP32-CYD Hardware
```

## Troubleshooting

### Build Issues

**ESP-IDF not found:**

```bash
. $IDF_PATH/export.sh
make check
```

**Port access denied (Linux):**

```bash
sudo usermod -a -G dialout $USER
```

### SD Card Issues

- Format as FAT32 (not exFAT)
- Create `/apps/`, `/system/`, `/data/` directories
- Check serial output for mount errors

### Display/Touch Issues

**✅ RESOLVED - Touch Working with Software SPI**

The CYD 2USB touch controller **CANNOT share the display's SPI bus**. The fix requires:

1. **Dedicated Touch Pins:**

   - Touch MOSI: GPIO 32 (NOT shared with display)
   - Touch SCLK: GPIO 25 (NOT shared with display)
   - Touch MISO: GPIO 39 (separate from display)
   - Touch CS: GPIO 33
   - Touch IRQ: GPIO 36

2. **Software SPI (Bit-Banging):**

   - Touch uses software SPI implementation (bit-banging)
   - ~500kHz clock speed (sufficient for XPT2046)
   - No hardware SPI bus conflicts

3. **Display SPI (Hardware):**
   - Display uses SPI2_HOST (HSPI)
   - Display MOSI: GPIO 13
   - Display SCLK: GPIO 14
   - Display MISO: Not used (-1)

**Key Learning:** ESP32 has limited SPI buses (SPI1 for flash, SPI2/HSPI, SPI3/VSPI). On CYD 2USB, the touch controller uses different physical pins than the display and requires software SPI to avoid bus conflicts.

See `components/espwin_touch/espwin_touch.c` for the software SPI implementation.

## Technical Details

### SPI Bus Configuration

The ESP32 has 3 SPI buses, but only 2 are available for peripherals:

- **SPI1_HOST**: Used by flash memory (unavailable)
- **SPI2_HOST (HSPI)**: Used by display (ST7789)
- **SPI3_HOST (VSPI)**: Used by SD card

**Touch Controller:** Uses **software SPI** (bit-banging) with dedicated pins (32, 25, 39). This avoids conflicts with the display and SD card hardware SPI buses.

### Why Software SPI for Touch?

1. **Pin Limitation:** Touch controller uses different physical pins than display
2. **Bus Conflicts:** Sharing hardware SPI between display (DMA) and touch (polling) causes read failures
3. **Performance:** Touch is slow (2MHz max), software SPI at ~500kHz is sufficient
4. **Reliability:** Eliminates SPI bus contention and timing issues

### Architecture

```
Display (ST7789)  →  SPI2_HOST (HSPI) - Hardware SPI + DMA
SD Card (FAT32)   →  SPI3_HOST (VSPI) - Hardware SPI + DMA
Touch (XPT2046)   →  Software SPI      - GPIO bit-banging
```

This configuration ensures all peripherals operate independently without conflicts.

## Roadmap

### v0.1.0 (Current - MVP)

- ✅ Boot system with file explorer UI
- ✅ Display & touch drivers
- ✅ SD card support
- ✅ Basic app API
- ✅ Sample hello world app
- ⏳ Complete ELF loader integration

### v0.2.0 (Next)

- ELF loader with esp_elf_loader component
- WiFi API implementation
- BLE API implementation
- App launcher grid view

### v1.0.0 (Future)

- App store/hub
- Settings menu
- OTA updates
- Multiple board support

## Pin Configuration (CYD 2USB) - VERIFIED WORKING

| Function | Pin | Function   | Pin |
| -------- | --- | ---------- | --- |
| LCD MOSI | 13  | Touch MOSI | 32  |
| LCD SCLK | 14  | Touch SCLK | 25  |
| LCD CS   | 15  | Touch MISO | 39  |
| LCD DC   | 2   | Touch CS   | 33  |
| LCD BL   | 21  | Touch IRQ  | 36  |
| SD MISO  | 19  | SD MOSI    | 23  |
| SD SCLK  | 18  | SD CS      | 5   |
| LED      | 4   |            |     |

**CRITICAL:** Touch uses **separate pins** and **software SPI** - it CANNOT share the display's hardware SPI bus.

## Component Status

| Component     | Status      | Notes                  |
| ------------- | ----------- | ---------------------- |
| Build System  | ✅ Complete | ESP-IDF + Makefiles    |
| BSP           | ✅ Complete | CYD 2USB support       |
| Display       | ✅ Complete | ST7789 + LVGL          |
| Touch         | ✅ Complete | XPT2046 (Software SPI) |
| SD Card       | ✅ Complete | FAT32                  |
| File Explorer | ✅ Complete | MVP UI                 |
| App API       | ✅ Complete | Display + System       |
| Sample App    | ✅ Complete | Hello World            |
| ELF Loader    | ⏳ TODO     | Needs esp_elf_loader   |
| WiFi API      | ⏳ TODO     | Stubs only             |
| BLE API       | ⏳ TODO     | Stubs only             |

## License

MIT License

## Contributing

This project is bootstrapped and ready for development. The core architecture is in place with modular, reusable components designed for growth.

Key areas for contribution:

- ELF loader integration
- WiFi/BLE API implementation
- Example apps
- Additional board support
- UI improvements
