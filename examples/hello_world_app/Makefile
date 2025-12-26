.PHONY: all build package clean help

APP_NAME = hello_world_app
MANIFEST = manifest.json
OUTPUT = $(APP_NAME).app

TOOLS_DIR = ../../tools
PACKAGE_TOOL = $(TOOLS_DIR)/package_app.py

help:
	@echo "Hello World App Build Commands"
	@echo "==============================="
	@echo ""
	@echo "  make build    - Build the app ELF"
	@echo "  make package  - Package as .app file"
	@echo "  make all      - Build and package"
	@echo "  make clean    - Clean build files"
	@echo "  make install  - Copy to SD card (set SDCARD_PATH)"
	@echo ""
	@echo "Options:"
	@echo "  SDCARD_PATH   - Path to SD card mount point"
	@echo ""
	@echo "Example:"
	@echo "  make all"
	@echo "  make install SDCARD_PATH=/media/sdcard"

all: build package

build:
	@echo "Building $(APP_NAME)..."
	@if [ -z "$$IDF_PATH" ]; then \
		echo "Error: IDF_PATH not set!"; \
		echo "Run: . $$IDF_PATH/export.sh"; \
		exit 1; \
	fi
	idf.py set-target esp32
	idf.py build
	@echo ""
	@echo "Build complete!"

package: build
	@echo "Packaging $(APP_NAME)..."
	@if [ ! -f "build/$(APP_NAME).elf" ]; then \
		echo "Error: ELF file not found. Run 'make build' first."; \
		exit 1; \
	fi
	python3 $(PACKAGE_TOOL) \
		--elf build/$(APP_NAME).elf \
		--manifest $(MANIFEST) \
		--output $(OUTPUT)
	@echo ""
	@echo "Package created: $(OUTPUT)"
	@echo "Copy to SD card: /sdcard/apps/$(OUTPUT)"

clean:
	@echo "Cleaning $(APP_NAME)..."
	rm -rf build
	rm -rf sdkconfig
	rm -rf sdkconfig.old
	rm -rf $(OUTPUT)
	@echo "Clean complete"

install: package
	@if [ -z "$(SDCARD_PATH)" ]; then \
		echo "Error: SDCARD_PATH not set."; \
		echo "Usage: make install SDCARD_PATH=/media/sdcard"; \
		exit 1; \
	fi
	@if [ ! -d "$(SDCARD_PATH)/apps" ]; then \
		echo "Creating apps directory..."; \
		mkdir -p $(SDCARD_PATH)/apps; \
	fi
	@echo "Installing to $(SDCARD_PATH)/apps/"
	cp $(OUTPUT) $(SDCARD_PATH)/apps/
	@echo "Installation complete!"

size:
	@echo "Analyzing $(APP_NAME) size..."
	idf.py size

info:
	@echo "App: $(APP_NAME)"
	@echo "Manifest: $(MANIFEST)"
	@echo "Output: $(OUTPUT)"
	@if [ -f "$(OUTPUT)" ]; then \
		echo "Package size: $$(du -h $(OUTPUT) | cut -f1)"; \
	fi

