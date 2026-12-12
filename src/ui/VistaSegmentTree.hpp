#pragma once

#include "raylib.h"
#include "core/SistemaLogistico.hpp"

namespace logistica::ui {

class VistaSegmentTree {
public:
    // Sincroniza controles locales al cambiar de escenario
    void sincronizar(const SistemaLogistico& sys);

    // Dibuja los controles interactivos del Modulo 1 dentro del panel lateral ImGui.
    // Retorna true si el usuario solicita saltar al Modulo 2 tras aplicar K sugerido.
    bool dibujar_panel(SistemaLogistico& sys);

    // Dibuja el grafico de barras + arbol binario animado en el canvas Raylib
    void dibujar_canvas(SistemaLogistico& sys, Rectangle area);

private:
    int query_l = 0;
    int query_r = 0;
    int franja_sel = 0;
    int delta_custom = 5;
};

} // namespace logistica::ui
