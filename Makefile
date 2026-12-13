CXX ?= g++
CC ?= cc
CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -O2 -fPIC -Iinclude
CPPFLAGS += -Iinclude
LDFLAGS += -Wl,-rpath,'$$ORIGIN'
CORE_SOURCES = src/core/Core.cpp src/core/ZipRom.cpp src/core/Cpu6502C.cpp src/core/Video.cpp src/core/Gtia.cpp src/core/Pokey.cpp src/core/CApi.cpp
CORE = build/libCipher5200.so
UIFLAGS =
UILIBS = -ldl -pthread -lz
.PHONY: all core frontend test clean
all: frontend
core: $(CORE)
$(CORE): $(CORE_SOURCES) $(wildcard include/Cipher5200/*.hpp include/Cipher5200/*.h src/core/*.hpp)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -DCIPHER5200_BUILDING_CORE -shared -Wl,-soname,libCipher5200.so $(CORE_SOURCES) -lz -o $@
frontend: build/Cipher5200
build/Cipher5200: $(CORE) src/frontend/DesktopMain.cpp $(wildcard src/frontend/*.hpp) src/frontend/sdl2_minimal.h src/frontend/DesktopStyle.h
	$(CXX) $(CXXFLAGS) $(UIFLAGS) src/frontend/DesktopMain.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o $@ $(UILIBS)
test: $(CORE)
	$(CXX) $(CXXFLAGS) tests/test_frontend_paths.cpp -o build/cipher5200_frontend_paths_tests
	./build/cipher5200_frontend_paths_tests
	$(CXX) $(CXXFLAGS) tests/test_core.cpp src/core/Input.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_core_tests
	$(CXX) $(CXXFLAGS) tests/test_cpu.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cpu_tests
	$(CXX) $(CXXFLAGS) tests/test_video.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_video_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp04.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp05.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp05_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp07.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp07_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp06.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp06_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp08.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp08_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp09.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp09_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp10.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp10_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp11.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp11_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp12.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp12_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp13.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp13_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp14.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp14_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp15.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp15_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp16.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp16_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp17.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp17_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp18.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp18_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp19.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_hardware_cp19_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp26.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp26_tests
	$(CXX) $(CXXFLAGS) tests/test_cpu_bus_cp26.cpp src/core/Cpu6502C.cpp -o build/cipher5200_cpu_bus_cp26_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp25.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp25_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp24.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp24_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp23.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp23_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp27.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp27_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp28.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp28_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp30.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp30_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp31.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp31_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp32.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp32_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp33.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp33_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp34.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp34_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp36.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp36_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp37.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp37_tests
	$(CXX) $(CXXFLAGS) tests/test_hardware_cp40.cpp -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_cp40_tests
	$(CC) -std=c11 -Wall -Wextra -Iinclude tests/test_abi.c -Lbuild -lCipher5200 $(LDFLAGS) -o build/cipher5200_abi_tests
	./build/cipher5200_core_tests
	./build/cipher5200_cpu_tests
	./build/cipher5200_abi_tests
	./build/cipher5200_video_tests
	./build/cipher5200_hardware_tests
	./build/cipher5200_hardware_cp05_tests
	./build/cipher5200_hardware_cp06_tests
	./build/cipher5200_hardware_cp07_tests
	./build/cipher5200_hardware_cp08_tests
	./build/cipher5200_hardware_cp09_tests
	./build/cipher5200_hardware_cp10_tests
	./build/cipher5200_hardware_cp11_tests
	./build/cipher5200_hardware_cp12_tests
	./build/cipher5200_hardware_cp13_tests
	./build/cipher5200_hardware_cp14_tests
	./build/cipher5200_hardware_cp15_tests
	./build/cipher5200_hardware_cp16_tests
	./build/cipher5200_hardware_cp17_tests
	./build/cipher5200_hardware_cp18_tests
	./build/cipher5200_hardware_cp19_tests
	./build/cipher5200_cp23_tests
	./build/cipher5200_cp24_tests
	./build/cipher5200_cp25_tests
	./build/cipher5200_cp26_tests
	./build/cipher5200_cpu_bus_cp26_tests
	./build/cipher5200_cp27_tests
	./build/cipher5200_cp28_tests
	./build/cipher5200_cp30_tests
	./build/cipher5200_cp31_tests
	./build/cipher5200_cp32_tests
	./build/cipher5200_cp33_tests
	./build/cipher5200_cp34_tests
	./build/cipher5200_cp36_tests
	./build/cipher5200_cp37_tests
	./build/cipher5200_cp40_tests
	$(CXX) $(CXXFLAGS) -Isrc/frontend tests/test_frontend_v03.cpp -Lbuild -lCipher5200 -lz $(LDFLAGS) -o build/cipher5200_frontend_v03_tests
	./build/cipher5200_frontend_v03_tests
	python3 tests/test_zip_loader_cp20.py build/libCipher5200.so
clean:
	rm -rf build
