CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Isrc -Ithird_party/imgui -Ithird_party/rlImGui
THIRD_PARTY_FLAGS := -std=c++17 -O2 -Ithird_party/imgui -Ithird_party/rlImGui

# Enlace estático con Raylib 5.5 + runtime de MinGW/UCRT64 para generar un .exe autocontenido
LDFLAGS := -l:libraylib.a -lopengl32 -lgdi32 -lwinmm -static -lstdc++ -lgcc -lpthread
TEST_LDFLAGS := -static -lstdc++ -lgcc -lpthread

BUILD_DIR := build
TARGET := $(BUILD_DIR)/despacho_urbano.exe
TEST_TARGET := $(BUILD_DIR)/test_algoritmos.exe

CORE_ALGO_SRCS := \
	src/core/Escenarios.cpp \
	src/core/SistemaLogistico.cpp \
	src/animation/AlgorithmTracer.cpp \
	src/algorithms/SegmentTree.cpp \
	src/algorithms/LoadBalancer.cpp \
	src/algorithms/DijkstraRouter.cpp

APP_SRCS := \
	src/main.cpp \
	src/ui/UiCommon.cpp \
	src/ui/VistaSegmentTree.cpp \
	src/ui/VistaBusquedaBinaria.cpp \
	src/ui/VistaDijkstra.cpp \
	$(CORE_ALGO_SRCS)

TEST_SRCS := \
	tests/test_algoritmos.cpp \
	$(CORE_ALGO_SRCS)

IMGUI_SRCS := \
	third_party/imgui/imgui.cpp \
	third_party/imgui/imgui_draw.cpp \
	third_party/imgui/imgui_tables.cpp \
	third_party/imgui/imgui_widgets.cpp \
	third_party/rlImGui/rlImGui.cpp

APP_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(APP_SRCS))
TEST_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(TEST_SRCS))
IMGUI_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(IMGUI_SRCS))

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(APP_OBJS) $(IMGUI_OBJS)
	@if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CXX) $^ -o $@ $(LDFLAGS)

$(TEST_TARGET): $(TEST_OBJS)
	@if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CXX) $^ -o $@ $(TEST_LDFLAGS)

$(BUILD_DIR)/src/%.o: src/%.cpp
	@if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/tests/%.o: tests/%.cpp
	@if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/third_party/%.o: third_party/%.cpp
	@if not exist "$(subst /,\,$(dir $@))" mkdir "$(subst /,\,$(dir $@))"
	$(CXX) $(THIRD_PARTY_FLAGS) -c $< -o $@

run: all
	$(subst /,\,$(TARGET))

test: $(TEST_TARGET)
	$(subst /,\,$(TEST_TARGET))

clean:
	@if exist "$(BUILD_DIR)" rmdir /S /Q "$(BUILD_DIR)"
