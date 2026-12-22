# Computer tests: no board needed. Firmware is built with PlatformIO.
CXXFLAGS := -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize=alignment -fno-sanitize-recover
CORE := $(wildcard lib/core/*.cpp)
DEPS := $(wildcard lib/core/*.h tests/*.h tests/shim/*.h)
PIXY := third_party/pixy2/src/host/arduino/libraries/Pixy2

.PHONY: test clean
test: build/test_protocol build/test_color_settle build/test_signatures build/test_blobs build/test_line build/test_official_library
	./build/test_protocol
	./build/test_color_settle
	./build/test_signatures
	./build/test_blobs
	./build/test_line
	./build/test_official_library

build/test_official_library: tests/test_official_library.cpp $(CORE) $(DEPS)
	./scripts/fetch_pixy2.sh
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -Itests/shim -isystem $(PIXY) $< $(CORE) -o $@

build/%: tests/%.cpp $(CORE) $(DEPS)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< $(CORE) -o $@

clean:
	rm -rf build
