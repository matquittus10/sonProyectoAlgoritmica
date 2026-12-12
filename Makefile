CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Isrc -Ithird_party/imgui -Ithird_party/rlImGui
THIRD_PARTY_FLAGS := -std=c++17 -O2 -Ithird_party/imgui -Ithird_party/rlImGui

# Enlace estático con Raylib 5.5 + runtime de MinGW/UCRT64 para generar un .exe autocontenido
LDFLAGS := -l:libraylib.a -lopengl32 -lgdi32 -lwinmm -static -lstdc++ -lgcc -lpthread

BUILD_DIR := build
TARGET := $(BUILD_DIR)/despacho_urbano.exe

APP_SRCS := \
	src/main.cpp \
	src/core/Escenarios.cpp

IMGUI_SRCS := \
	third_party/imgui/imgui.cpp \
	third_party/imgui/imgui_draw.cpp \
	third_party/imgui/imgui_tables.cpp \
	third_party/imgui/imgui_widgets.cpp \
	third_party/rlImGui/rlImGui.cpp

APP_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(APP_SRCS))
IMGUI_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(IMGUI_SRCS))

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(APP_OBJS) $(IMGUI_OBJS)
	@if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CXX) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/src/%.o: src/%.cpp
	@if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/third_party/%.o: third_party/%.cpp
	@if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CXX) $(THIRD_PARTY_FLAGS) -c $< -o $@

run: all
	$(subst /,\,$(TARGET))

clean:
	@if exist "$(BUILD_DIR)" rmdir /S /Q "$(BUILD_DIR)"
