

APP       ?= 3dviewer
BUILD_DIR ?= build            
CONFIG    ?= Release
CMAKE     ?= cmake
QT_PREFIX ?=                  


DESTDIR ?=
PREFIX  ?= /usr/local
BINDIR  := $(PREFIX)/bin
DATADIR := $(PREFIX)/share/$(APP)
DOCDIR  := $(PREFIX)/share/doc/$(APP)

EXE_EXT :=
ifeq ($(OS),Windows_NT)
  EXE_EXT := .exe
endif


BD      := $(strip $(BUILD_DIR))
BIN     := $(BD)/$(APP)$(EXE_EXT)
MESHGEN := $(BD)/meshgen

.PHONY: help build run clean rebuild \
        meshgen gen_100k gen_1m gen_1m_tri gen_clean \
        run_100k run_1m gcov_report

help:
	@echo "make run            — собрать и запустить (в src/build)"
	@echo "make build                  — только сборка"
	@echo "make install                — установить в PREFIX (по умолчанию /usr/local)"
	@echo "make uninstall              — удалить установленные файлы"
	@echo "make clean                  — удалить src/build"
	@echo "make gen_100k|gen_1m       — сгенерировать модели в src/build/models"
	@echo "make run_100k|run_1m       — сгенерировать и запустить"
	@echo "make gcov_report            — собрать с coverage и создать отчет"
	@echo ""
	@echo "Переменные установки:"
	@echo "  PREFIX=/path              — префикс установки (по умолчанию /usr/local)"
	@echo "  DESTDIR=/path             — staging directory для пакетов"
	@echo ""
	@echo "Примеры:"
	@echo "  make install PREFIX=$$HOME/.local"
	@echo "  make install DESTDIR=/tmp/package PREFIX=/usr"
	@echo ""
	@echo "Другие переменные: CONFIG=Debug/Release, QT_PREFIX=... (macOS)"


$(BD)/CMakeCache.txt:
	@$(CMAKE) -S . -B "$(BD)" -DCMAKE_BUILD_TYPE=$(CONFIG) $(if $(QT_PREFIX),-DCMAKE_PREFIX_PATH="$(QT_PREFIX)",) $(if $(ENABLE_COVERAGE),-DENABLE_COVERAGE=ON,)

all: install

install: build
	@echo "Installing $(APP) to $(DESTDIR)$(PREFIX)..."
	@mkdir -p "$(DESTDIR)$(BINDIR)"
	@mkdir -p "$(DESTDIR)$(DATADIR)/models"
	@mkdir -p "$(DESTDIR)$(DOCDIR)"
	@install -m 755 "$(BIN)" "$(DESTDIR)$(BINDIR)/$(APP)$(EXE_EXT)"
	@if [ -d "$(BD)/models" ] && [ -n "$$(ls -A $(BD)/models 2>/dev/null)" ]; then \
		echo "Installing models..."; \
		cp -r "$(BD)/models/"* "$(DESTDIR)$(DATADIR)/models/" 2>/dev/null || true; \
	fi
	@if [ -f "dvi/documentation.html" ]; then \
		echo "Installing documentation..."; \
		cp dvi/documentation.html "$(DESTDIR)$(DOCDIR)/" 2>/dev/null || true; \
	fi
	@echo "Installation complete:"
	@echo "  Binary: $(DESTDIR)$(BINDIR)/$(APP)$(EXE_EXT)"
	@echo "  Models: $(DESTDIR)$(DATADIR)/models/"
	@echo "  Docs:   $(DESTDIR)$(DOCDIR)/"

uninstall:
	@echo "Uninstalling $(APP) from $(DESTDIR)$(PREFIX)..."
	@rm -f "$(DESTDIR)$(BINDIR)/$(APP)$(EXE_EXT)"
	@rm -rf "$(DESTDIR)$(DATADIR)"
	@rm -rf "$(DESTDIR)$(DOCDIR)"
	@echo "Uninstallation complete."

dvi:
	@mkdir -p dvi
	@echo "Generating documentation..."
	@if [ ! -f "dvi/documentation.html" ]; then \
		echo "⚠ documentation.html not found in dvi/ directory"; \
		echo "Please create dvi/documentation.html manually or generate it"; \
	else \
		echo "✓ HTML documentation: dvi/documentation.html"; \
	fi
	@if command -v pdflatex >/dev/null 2>&1 && [ -f "dvi/documentation.tex" ]; then \
		cd dvi && pdflatex documentation.tex >/dev/null 2>&1 || true; \
		echo "✓ PDF generated: dvi/documentation.pdf"; \
	elif command -v latex >/dev/null 2>&1 && [ -f "dvi/documentation.tex" ]; then \
		cd dvi && latex documentation.tex >/dev/null 2>&1 || true; \
		echo "✓ DVI generated: dvi/documentation.dvi"; \
	else \
		echo "⚠ LaTeX not found or documentation.tex missing (skipping DVI/PDF)"; \
	fi
	@echo "Documentation available in dvi/ directory"

dist:
	tar -czvf 3dviewer.tar.gz app controller model tests tools view CMakeLists.txt Makefile

format:
	cp ../materials/linters/.clang-format .
	clang-format --version
	find . -name "*.c" -or -name "*.h" -or -name "*.cpp" -or -name "*.cc" -or -name "*.tpp" \
	| xargs clang-format -style=file -i
	rm -f .clang-format

check_format:
	cp ../materials/linters/.clang-format .
	clang-format --version
	find . -name "*.c" -or -name "*.h" -or -name "*.cpp" -or -name "*.cc" -or -name "*.tpp" \
	| xargs clang-format -style=file -n
	rm -f .clang-format


build: $(BD)/CMakeCache.txt
	@$(CMAKE) --build "$(BD)" -j


run: build
	@printf ">> RUN %s\n" "$(BIN)"
	@"$(BIN)"


clean:
	@rm -rf "$(BD)"

rebuild: clean build


meshgen: build
	@$(CMAKE) --build "$(BD)" --target meshgen

gen_100k: meshgen
	@mkdir -p "$(BD)/models"
	@"$(MESHGEN)" grid 316 316 "$(BD)/models/grid_100k.obj"

gen_1m: meshgen
	@mkdir -p "$(BD)/models"
	@"$(MESHGEN)" grid 1000 1000 "$(BD)/models/grid_1M.obj"

gen_1m_tri: meshgen
	@mkdir -p "$(BD)/models"
	@"$(MESHGEN)" grid 1000 1000 "$(BD)/models/grid_1M_tri.obj" tri

gen_clean:
	@rm -f "$(BD)/models/grid_100k.obj" "$(BD)/models/grid_1M.obj" "$(BD)/models/grid_1M_tri.obj"


run_100k: gen_100k run_desktop
run_1m:   gen_1m   run_desktop

.PHONY: test tests
test: build
	@$(CMAKE) --build "$(BD)" --target unit_tests
	@ctest --test-dir "$(BD)" --output-on-failure

tests: test


gcov_report: clean
	@echo "Building with coverage enabled..."
	@$(MAKE) build ENABLE_COVERAGE=1 CONFIG=Debug
	@echo "Running tests..."
	@$(MAKE) test ENABLE_COVERAGE=1 CONFIG=Debug
	@echo ""
	@echo "Generating coverage report with lcov..."
	@if command -v lcov >/dev/null 2>&1 && command -v genhtml >/dev/null 2>&1; then \
		mkdir -p "$(BD)/coverage" && \
		cd "$(BD)" && \
		lcov --capture --directory . --output-file coverage/coverage.info \
			--ignore-errors gcov,unsupported,inconsistent,format,empty 2>/dev/null || true && \
		lcov --remove coverage/coverage.info \
			'/usr/*' '/opt/*' '*_autogen/*' '*googletest*' '*_deps/*' '*gtest*' \
			--output-file coverage/coverage.info \
			--ignore-errors gcov,unsupported,inconsistent,format 2>/dev/null || true && \
		genhtml coverage/coverage.info --output-directory coverage/html \
			--ignore-errors gcov,unsupported,inconsistent,category 2>/dev/null || true && \
		echo "" && \
		echo "HTML report generated at: $(BD)/coverage/html/index.html"; \
		echo "Open it in your browser to view coverage details."; \
		lcov --summary coverage/coverage.info --ignore-errors gcov,unsupported,inconsistent 2>/dev/null | grep -E "lines|functions|branches" || true; \
	else \
		echo "lcov/genhtml not found. Install with:"; \
		echo "  macOS: brew install lcov"; \
		echo "  Linux: sudo apt-get install lcov"; \
	fi