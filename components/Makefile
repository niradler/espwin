.PHONY: all list clean help

COMPONENTS = espwin_init espwin_bsp espwin_display espwin_touch \
             espwin_sdcard espwin_ui espwin_app_runtime espwin_api \
             espwin_wifi espwin_ble

help:
	@echo "ESPWin Components"
	@echo "================="
	@echo ""
	@echo "Available components:"
	@for comp in $(COMPONENTS); do \
		echo "  - $$comp"; \
	done
	@echo ""
	@echo "Commands:"
	@echo "  make list  - List all components with descriptions"
	@echo "  make clean - Clean all component builds"

list:
	@echo "ESPWin Components:"
	@echo ""
	@echo "Core System:"
	@echo "  espwin_init         - System initialization"
	@echo "  espwin_bsp          - Board Support Package (CYD 2USB)"
	@echo ""
	@echo "Hardware Drivers:"
	@echo "  espwin_display      - ST7789 display + LVGL"
	@echo "  espwin_touch        - XPT2046 touch input"
	@echo "  espwin_sdcard       - SD card FAT32 filesystem"
	@echo ""
	@echo "UI & Runtime:"
	@echo "  espwin_ui           - User interface (file explorer)"
	@echo "  espwin_app_runtime  - ELF app loader runtime"
	@echo ""
	@echo "App SDK:"
	@echo "  espwin_api          - App development API"
	@echo "  espwin_wifi         - WiFi management API"
	@echo "  espwin_ble          - Bluetooth LE API"

clean:
	@echo "Note: Component cleaning is handled by main Makefile"
	@echo "Run: make clean from project root"

all: list

