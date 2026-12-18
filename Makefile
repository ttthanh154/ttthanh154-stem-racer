PLATFORM ?= linux
EDITION ?= gestures
OUT = build/$(PLATFORM)$(suffix_ed)
SDL = vendor/SDL3
IMGUI = vendor/imgui
CPPFLAGS := -DNDEBUG -DIMGUI_DISABLE_DEMO_WINDOWS -Ivendor -I$(SDL)/include -I$(IMGUI) -I$(IMGUI)/backends -Isrc
CXXFLAGS := -std=c++20 -O2 -ffunction-sections -fdata-sections
LINKFLAGS := -s -Wl,--gc-sections -static-libgcc -static-libstdc++
SOURCES := $(wildcard src/*.cpp)
ifeq ($(EDITION),keys)
  suffix_ed := -keys
  CPPFLAGS += -DRACER_KEYS
  RCFLAGS := -DRACER_KEYS
  SOURCES := $(filter-out src/arm_ui.cpp src/gestures.cpp src/detector.cpp src/motion.cpp src/tracker.cpp src/webcam.cpp,$(SOURCES))
else ifeq ($(EDITION),gestures)
  SOURCES := $(filter-out src/keyboard.cpp,$(SOURCES))
else
  $(error EDITION must be keys or gestures)
endif
# The two executables share Dear ImGui objects, never game objects.
GUI := $(wildcard $(IMGUI)/*.cpp $(IMGUI)/backends/*.cpp)
OBJECTS := $(SOURCES:%.cpp=$(OUT)/%.o) $(GUI:%.cpp=build/$(PLATFORM)/%.o)
ifeq ($(PLATFORM),windows)
  CROSS ?= x86_64-w64-mingw32-
  CXX = $(CROSS)g++
  LIBS = $(SDL)/win/libSDL3.dll.a -mwindows -static
  APP = $(OUT)/Xe-dua-Thong-thai.exe
  RUNTIME = $(OUT)/SDL3.dll $(if $(filter gestures,$(EDITION)),$(OUT)/onnxruntime.dll)
  OBJECTS += $(OUT)/icon.o
else
  APP = $(OUT)/Xe-dua-Thong-thai
  LIBS = $(SDL)/linux/libSDL3.so.0 -Wl,-rpath,'$$ORIGIN' -pthread
  RUNTIME = $(OUT)/libSDL3.so.0 $(if $(filter gestures,$(EDITION)),$(OUT)/libonnxruntime.so)
endif

.PHONY: all resources libs test
all: $(APP) resources
libs: $(filter build/$(PLATFORM)/vendor/%,$(OBJECTS))
resources: $(RUNTIME)
	@mkdir -p $(OUT)
	@mkdir -p $(OUT)/assets
	@cp -r assets/art assets/fonts assets/licenses assets/stem.json $(OUT)/assets/
ifeq ($(EDITION),gestures)
	@cp -r assets/models $(OUT)/assets/
endif
$(OUT)/SDL3.dll: $(SDL)/win/SDL3.dll
	@mkdir -p $(OUT)
	cp $< $@
$(OUT)/libSDL3.so.0: $(SDL)/linux/libSDL3.so.0
	@mkdir -p $(OUT)
	cp $< $@
$(OUT)/onnxruntime.dll: vendor/onnxruntime/win/onnxruntime.dll
	@mkdir -p $(OUT)
	cp $< $@
$(OUT)/libonnxruntime.so: vendor/onnxruntime/linux/libonnxruntime.so
	@mkdir -p $(OUT)
	cp $< $@
$(APP): $(OBJECTS)
	$(CXX) $(OBJECTS) $(LINKFLAGS) $(LIBS) -o $@
build/$(PLATFORM)/vendor/%.o: vendor/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(filter-out -DRACER_KEYS,$(CPPFLAGS)) $(CXXFLAGS) -MMD -MP -c $< -o $@
$(OUT)/src/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
$(OUT)/icon.o: scripts/icon.rc src/identity.h scripts/kart.ico
	@mkdir -p $(OUT)
	$(CROSS)windres $(RCFLAGS) --codepage=65001 -I scripts -I src -i $< -o $@
test: all
	SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy $(APP) --self-test
-include $(OBJECTS:.o=.d)
