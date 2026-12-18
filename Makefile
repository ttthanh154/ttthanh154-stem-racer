PLATFORM ?= linux
OUT = build/$(PLATFORM)
SDL = vendor/SDL3
IMGUI = vendor/imgui
CPPFLAGS := -DNDEBUG -DIMGUI_DISABLE_DEMO_WINDOWS -Ivendor -I$(SDL)/include -I$(IMGUI) -I$(IMGUI)/backends -Isrc
CXXFLAGS := -std=c++20 -O2 -ffunction-sections -fdata-sections
LINKFLAGS := -s -Wl,--gc-sections -static-libgcc -static-libstdc++
SOURCES := $(wildcard $(IMGUI)/*.cpp $(IMGUI)/backends/*.cpp src/*.cpp)
OBJECTS := $(SOURCES:%.cpp=$(OUT)/%.o)
ifeq ($(PLATFORM),windows)
  CROSS ?= x86_64-w64-mingw32-
  CXX = $(CROSS)g++
  LIBS = $(SDL)/win/libSDL3.dll.a -mwindows -static
  APP = $(OUT)/Xe-dua-Thong-thai.exe
  RUNTIME = $(OUT)/SDL3.dll
  OBJECTS += $(OUT)/icon.o
else
  APP = $(OUT)/Xe-dua-Thong-thai
  LIBS = $(SDL)/linux/libSDL3.so.0 -Wl,-rpath,'$$ORIGIN' -pthread
  RUNTIME = $(OUT)/libSDL3.so.0
endif

.PHONY: all resources libs test
all: $(APP) resources
libs: $(filter $(OUT)/vendor/%,$(OBJECTS))
resources: $(RUNTIME)
	@mkdir -p $(OUT)
	@cp -r assets $(OUT)/
$(OUT)/SDL3.dll: $(SDL)/win/SDL3.dll
	@mkdir -p $(OUT)
	cp $< $@
$(OUT)/libSDL3.so.0: $(SDL)/linux/libSDL3.so.0
	@mkdir -p $(OUT)
	cp $< $@
$(APP): $(OBJECTS)
	$(CXX) $(OBJECTS) $(LINKFLAGS) $(LIBS) -o $@
$(OUT)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
$(OUT)/icon.o: scripts/icon.rc src/identity.h scripts/kart.ico
	@mkdir -p $(OUT)
	$(CROSS)windres --codepage=65001 -I scripts -I src -i $< -o $@
test: all
	SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy $(APP) --self-test
-include $(OBJECTS:.o=.d)
