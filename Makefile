CXX ?= clang++
SDL_CFLAGS := $(shell pkg-config --cflags sdl3)
SDL_LIBS   := $(shell pkg-config --libs sdl3)
FT_CFLAGS  := $(shell pkg-config --cflags freetype2)
FT_LIBS    := $(shell pkg-config --libs freetype2)

CXXFLAGS ?= -std=c++20 -O3 -Wall -Wextra -MMD -MP -Isrc -Ivendor/nogravity/include $(SDL_CFLAGS) $(FT_CFLAGS) -pthread
LDFLAGS := $(SDL_LIBS) $(FT_LIBS) -pthread

SRCS := \
	src/main.cpp \
	src/sim/engine_presets.cpp \
	src/sim/manifold_session.cpp \
	src/sim/audio_synth.cpp \
	src/render/font_atlas.cpp \
	src/render/canvas_2d.cpp \
	src/render/engine_renderer.cpp \
	src/ui/cockpit_ui.cpp \
	vendor/nogravity/src/thermo/gas.cpp \
	vendor/nogravity/src/thermo/engine_sim.cpp

OBJS := $(patsubst %.cpp,build/obj/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)
TARGET := build/Manifold

-include $(DEPS)

.PHONY: all run smoke-test clean

all: $(TARGET)

build/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

smoke-test: $(TARGET)
	./$(TARGET) --smoke-test 12 --no-audio

clean:
	rm -rf build
