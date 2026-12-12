#pragma once

#include "raylib.h"
#include "imgui.h"
#include "animation/Reproductor.hpp"

#include <string>

namespace logistica::ui {

// Colores consistentes para identificar hasta 8 repartidores en todos los modulos
Color color_repartidor(int idx);

// Dibuja el widget estandar de reproduccion paso a paso en el panel lateral ImGui
void dibujar_controles_reproductor(const char* id_sufijo,
                                   ReproductorAnimacion& player,
                                   const std::string& titulo_paso,
                                   const std::string& desc_paso);

// Dibuja un badge/etiqueta redondeada en el canvas Raylib
void dibujar_badge(float x, float y, const char* texto, Color fondo, Color texto_col = WHITE, int font_size = 13);

// Dibuja la caja inferior de explicacion del paso actual sobre el canvas Raylib
void dibujar_pie_explicacion(Rectangle area, const std::string& titulo, const std::string& descripcion,
                             int paso_actual, int total_pasos, Color acento);

} // namespace logistica::ui
