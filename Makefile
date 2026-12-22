# Only builds the common library's test executables.
CXX ?= c++
UV ?= uv
WORKSPACE ?= ..
COMMON_FLAGS = -std=c++20 -Wall -Wextra -Werror -O2 -fno-exceptions -fno-rtti -Iinclude
HEADERS = $(wildcard include/pm/*/*.hpp include/pm/*/*/*.hpp)

.PHONY: test compare audit graphics drag
test: build/versioned build/instrument-layout build/surface-map build/execution-storage build/execution build/compliant-contact build/core build/adapter build/engines build/studio build/models build/contact build/cross-pickup build/owned-model
	./build/versioned
	./build/instrument-layout
	./build/surface-map
	./build/execution-storage
	./build/execution
	./build/compliant-contact
	./build/adapter
	./build/core
	./build/studio
	./build/engines
	./build/models
	./build/contact
	./build/cross-pickup
	./build/owned-model
	node tests/test-control-search.mjs
	node tests/test-execution.mjs
	node tests/test-surface-map.mjs
	node tests/test-studio-panel.mjs
	PYTHONDONTWRITEBYTECODE=1 $(UV) run -m unittest discover -s tests -p 'test_*.py'

build/execution-storage: tests/execution-storage.cpp $(HEADERS)
build/execution: tests/execution.cpp $(HEADERS)
build/instrument-layout: tests/instrument-layout.cpp $(HEADERS)
build/surface-map: tests/surface-map.cpp $(HEADERS)
build/compliant-contact: tests/compliant-contact.cpp $(HEADERS)
build/studio: tests/studio.cpp $(HEADERS) include/pm/ui/model_panel.inc
build/models: tests/models.cpp $(HEADERS)
build/contact: tests/contact.cpp $(HEADERS)
build/cross-pickup: tests/cross-pickup.cpp $(HEADERS)
build/owned-model: tests/owned-model.cpp $(HEADERS)
build/core: tests/core.cpp $(HEADERS)
build/engines: tests/engines.cpp $(HEADERS)
build/adapter: examples/adapter.cpp $(HEADERS)
build/versioned: tests/versioned.cpp $(HEADERS)
build/versioned build/core build/adapter build/engines build/studio build/models build/contact build/cross-pickup build/owned-model build/execution build/execution-storage build/compliant-contact build/surface-map build/instrument-layout:
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(COMMON_FLAGS) $(CXXFLAGS) -UNDEBUG $< -o $@

audit:
	PYTHONDONTWRITEBYTECODE=1 $(UV) run tools/audit.py --strict "$(WORKSPACE)"

compare:
	CXX="$(CXX)" PYTHONDONTWRITEBYTECODE=1 $(UV) run tests/compare.py "$(WORKSPACE)"

# Optional integrations. Supply your own matching bgfx headers and objects.
graphics:
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(COMMON_FLAGS) $(CXXFLAGS) -UNDEBUG tests/graphics.cpp $(BGFX_LIBS) -o build/graphics
	$(RUNNER) ./build/graphics

drag:
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(COMMON_FLAGS) $(CXXFLAGS) -c src/file_drag.cpp -o build/file_drag.o
