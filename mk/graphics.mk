GFXFLAGS = -std=c++20 -msse4.2 -DBGFX_CONFIG_MULTITHREADED=0 -O2 -fPIC -fvisibility=hidden -ffunction-sections -fdata-sections -DBX_CONFIG_DEBUG=0 -DBIMG_CONFIG_DECODE_ASTC=0 -Ivendor/bx/include -Ivendor/bx/include/compat/linux -Ivendor/bx/3rdparty -Ivendor/bimg/include -Ivendor/bgfx/include -Ivendor/bgfx/3rdparty -Ivendor/bgfx/3rdparty/khronos -Ivendor/bgfx/3rdparty/directx-headers/include/wsl/stubs -Ivendor/bgfx/3rdparty/directx-headers/include/directx -Ivendor/bgfx/3rdparty/directx-headers/include -DBGFX_CONFIG_RENDERER_VULKAN=1 -DBGFX_CONFIG_RENDERER_OPENGL=33
graphics: build/bx.o build/bimg.o build/bgfx.o
build/bx.o: vendor/bx/src/amalgamated.cpp
	mkdir -p build
	$(CXX) $(GFXFLAGS) -c $< -o $@
build/bimg.o: vendor/bimg/src/image.cpp
	mkdir -p build
	$(CXX) $(GFXFLAGS) -c $< -o $@
build/bgfx.o: vendor/bgfx/src/amalgamated.cpp
	mkdir -p build
	$(CXX) $(GFXFLAGS) -c $< -o $@
