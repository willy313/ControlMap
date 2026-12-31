# Control Map without Fusion: tests, and the windows of the editor. The extension itself is built by .github/workflows/build.yml
FLAGS := -std=c++17 -Wall -Wextra -MMD -MP
CORE := $(wildcard core/*.cpp)
FUSION := $(filter-out extension/Edittime.cpp,$(wildcard extension/*.cpp))
TESTS := $(wildcard tests/*.cpp)

# The SDK gives a constant the name of its type, which gcc does not like
GCC_ONLY := $(shell $(CXX) --version | grep -q -i clang || echo -Wno-changes-meaning)

.PHONY: test test-safe test-all windows clean

test:
	@$(MAKE) --no-print-directory test-all BUILD=build/test FLAGS='$(FLAGS) -O1'
test-safe:
	@$(MAKE) --no-print-directory test-all BUILD=build/safe FLAGS='$(FLAGS) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all'
test-all: $(BUILD)/core-tests $(BUILD)/fusion-tests
	python3 extension/menus.py --check
	$(BUILD)/core-tests
	$(BUILD)/fusion-tests

$(BUILD)/core-tests: $(patsubst %.cpp,$(BUILD)/%.o,$(CORE) $(TESTS))
	$(CXX) $(FLAGS) $^ -o $@
$(BUILD)/fusion-tests: $(patsubst %.cpp,$(BUILD)/%.o,$(CORE) tests/main.cpp) $(patsubst %.cpp,$(BUILD)/fusion/%.o,$(FUSION) $(wildcard tests/fusion/*.cpp))
	$(CXX) $(FLAGS) $^ -o $@
$(BUILD)/fusion/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) -Itests/fusion -I. $(GCC_ONLY) -c $< -o $@
$(BUILD)/%.o: %.cpp
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) -c $< -o $@

# The Windows parts as a Windows program, see tools/windows.cpp. Needs MinGW
windows: build/windows.exe
build/windows.exe: $(CORE) $(filter-out %/Platform.cpp,$(wildcard extension/windows/*.cpp)) tools/windows.cpp $(wildcard core/*.h extension/*.hpp extension/windows/*.hpp)
	@mkdir -p build
	i686-w64-mingw32-g++-posix -std=c++17 -O1 -Wall -Wextra -I. -DUNICODE -D_UNICODE -municode -static $(filter %.cpp,$^) -o $@ -lcomctl32 -luxtheme -lgdi32

clean:
	rm -rf build
-include $(shell find build -name '*.d' 2>/dev/null)
