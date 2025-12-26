.PHONY: all build flash monitor clean fullclean menuconfig size app help setup

PROJECT_NAME = espwin
PORT ?= COM3
BAUD ?= 115200

help:
	@echo "ESPWin Makefile Commands"
	@echo "========================"
	@echo ""
	@echo "OS Build Commands:"
	@echo "  make build       - Build the OS firmware"
	@echo "  make flash       - Flash firmware to device"
	@echo "  make monitor     - Open serial monitor"
	@echo "  make all         - Build and flash"
	@echo "  make clean       - Clean build files"
	@echo "  make fullclean   - Full clean (removes all)"
	@echo "  make menuconfig  - Configure ESP-IDF settings"
	@echo "  make size        - Show binary size analysis"
	@echo ""
	@echo "App Commands:"
	@echo "  make app APP=hello_world_app  - Build specific app"
	@echo "  make apps        - Build all example apps"
	@echo "  make list-apps   - List available apps"
	@echo ""
	@echo "Setup Commands:"
	@echo "  make setup       - Setup build environment"
	@echo "  make check       - Check prerequisites"
	@echo ""
	@echo "Options:"
	@echo "  PORT=COM3        - Serial port (default: COM3)"
	@echo "  BAUD=115200      - Baud rate (default: 115200)"
	@echo ""
	@echo "Examples:"
	@echo "  make build"
	@echo "  make flash PORT=/dev/ttyUSB0"
	@echo "  make app APP=hello_world_app"

all: build flash

setup:
	@echo "Setting up ESP-IDF environment..."
	cd C:\Espressif\frameworks\esp-idf-v5.5.2 ; .\install.bat
	@if [ -z "$$IDF_PATH" ]; then \
		echo "Error: IDF_PATH not set!"; \
		echo "Run: . $$IDF_PATH/export.sh"; \
		exit 1; \
	fi
	@echo "ESP-IDF Path: $$IDF_PATH"
	@echo "Setting target to ESP32..."
	idf.py set-target esp32

check:
	@echo "Checking prerequisites..."
	@command -v idf.py >/dev/null 2>&1 || { echo "Error: idf.py not found. Install ESP-IDF first."; exit 1; }
	@command -v python3 >/dev/null 2>&1 || { echo "Error: python3 not found."; exit 1; }
	@if [ -z "$$IDF_PATH" ]; then \
		echo "Error: IDF_PATH not set. Run: . $$IDF_PATH/export.sh"; \
		exit 1; \
	fi
	@echo "✓ All prerequisites OK"

build: check
	@echo "Building $(PROJECT_NAME)..."
	C:\Espressif\frameworks\esp-idf-v5.5.2\export.ps1 ; idf.py build && idf.py -p COM18 flash
	@echo ""
	@echo "Build complete! Flash with: make flash"

flash: check
	@echo "Flashing to $(PORT)..."
	idf.py -p $(PORT) flash

monitor: check
	@echo "Opening monitor on $(PORT)..."
	idf.py -p $(PORT) -b $(BAUD) monitor

flash-monitor: check
	@echo "Flashing and monitoring $(PORT)..."
	idf.py -p $(PORT) flash monitor

clean:
	@echo "Cleaning build files..."
	idf.py fullclean

fullclean: clean
	@echo "Removing all build artifacts..."
	rm -rf build
	rm -rf sdkconfig
	rm -rf sdkconfig.old
	rm -rf dependencies.lock
	rm -rf managed_components
	@echo "Full clean complete"

flash-full:
	cd C:\Projects\embedded\espwin ; C:\Espressif\frameworks\esp-idf-v5.5.2\export.ps1 ; idf.py fullclean ; idf.py build ; idf.py -p $(PORT) flash monitor

menuconfig: check
	@echo "Opening menuconfig..."
	idf.py menuconfig

size: check
	@echo "Analyzing binary size..."
	idf.py size
	@echo ""
	idf.py size-components
	@echo ""
	idf.py size-files

app:
	@if [ -z "$(APP)" ]; then \
		echo "Error: APP not specified."; \
		echo "Usage: make app APP=hello_world_app"; \
		exit 1; \
	fi
	@echo "Building app: $(APP)"
	@cd examples/$(APP) && $(MAKE) build

apps:
	@echo "Building all example apps..."
	@for app in examples/*/; do \
		if [ -f "$$app/Makefile" ]; then \
			echo "Building $$app..."; \
			cd "$$app" && $(MAKE) build && cd ../..; \
		fi \
	done

list-apps:
	@echo "Available apps:"
	@for app in examples/*/; do \
		echo "  - $$(basename $$app)"; \
	done

erase-flash:
	@echo "Erasing flash on $(PORT)..."
	idf.py -p $(PORT) erase-flash

partition-table:
	@echo "Showing partition table..."
	idf.py partition-table

format:
	@echo "Formatting code (if clang-format available)..."
	@find components -name '*.c' -o -name '*.h' | xargs -r clang-format -i
	@find main -name '*.c' -o -name '*.h' | xargs -r clang-format -i
	@echo "Code formatting complete"

tags:
	@echo "Generating ctags..."
	@ctags -R --exclude=build --exclude=.git components main examples

docs:
	@echo "Documentation files:"
	@echo "  README.md"
	@echo "  QUICKSTART.md"
	@echo "  STRUCTURE.md"
	@echo "  PROJECT_BOOTSTRAP.md"
	@echo "  docs/APP_DEVELOPMENT.md"
	@echo "  docs/BUILD_GUIDE.md"
	@echo "  plan.md"

info:
	@echo "Project: $(PROJECT_NAME)"
	@echo "Port: $(PORT)"
	@echo "Baud: $(BAUD)"
	@echo "IDF Path: $$IDF_PATH"
	@echo ""
	@echo "Components:"
	@ls -1 components/
	@echo ""
	@echo "Examples:"
	@ls -1 examples/

