.PHONY: all help view list

DOCS = README.md QUICKSTART.md STRUCTURE.md PROJECT_BOOTSTRAP.md \
       APP_DEVELOPMENT.md BUILD_GUIDE.md

help:
	@echo "ESPWin Documentation"
	@echo "===================="
	@echo ""
	@echo "Commands:"
	@echo "  make list    - List all documentation files"
	@echo "  make view    - View documentation in browser (if available)"
	@echo "  make stats   - Show documentation statistics"

list:
	@echo "Available Documentation:"
	@echo ""
	@echo "Getting Started:"
	@echo "  ../README.md           - Project overview"
	@echo "  ../QUICKSTART.md       - 5-minute setup guide"
	@echo "  ../STRUCTURE.md        - Project structure"
	@echo ""
	@echo "Developer Guides:"
	@echo "  APP_DEVELOPMENT.md     - How to create apps"
	@echo "  BUILD_GUIDE.md         - Build instructions"
	@echo ""
	@echo "Technical:"
	@echo "  ../PROJECT_BOOTSTRAP.md - Bootstrap summary"
	@echo "  ../plan.md             - Complete architecture"

stats:
	@echo "Documentation Statistics:"
	@echo ""
	@for doc in $(DOCS); do \
		if [ -f "../$$doc" ]; then \
			lines=$$(wc -l < "../$$doc"); \
			echo "  $$doc: $$lines lines"; \
		elif [ -f "$$doc" ]; then \
			lines=$$(wc -l < "$$doc"); \
			echo "  $$doc: $$lines lines"; \
		fi \
	done
	@echo ""
	@total=$$(find .. -name "*.md" -exec wc -l {} + | tail -1 | awk '{print $$1}'); \
	echo "Total documentation: $$total lines"

view:
	@echo "Opening documentation..."
	@command -v grip >/dev/null 2>&1 && grip ../README.md || \
		echo "Install grip for markdown preview: pip install grip"

all: list

