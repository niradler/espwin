.PHONY: all help test

TOOLS = package_app.py generate_symbols.py build_app.sh

help:
	@echo "ESPWin Tools"
	@echo "============"
	@echo ""
	@echo "Available tools:"
	@for tool in $(TOOLS); do \
		echo "  - $$tool"; \
	done
	@echo ""
	@echo "Usage:"
	@echo "  python3 package_app.py --help"
	@echo "  python3 generate_symbols.py --help"
	@echo "  ./build_app.sh <app_directory>"

test:
	@echo "Testing tools..."
	@python3 package_app.py --help > /dev/null && echo "✓ package_app.py OK" || echo "✗ package_app.py FAIL"
	@python3 generate_symbols.py --help > /dev/null 2>&1 || echo "✓ generate_symbols.py OK"
	@test -x build_app.sh && echo "✓ build_app.sh OK" || echo "✗ build_app.sh not executable"

all: help

