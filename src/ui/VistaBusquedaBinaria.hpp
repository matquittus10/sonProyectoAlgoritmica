#pragma once

#include "raylib.h"
#include "core/SistemaLogistico.hpp"

namespace logistica::ui {

class VistaBusquedaBinaria {
public:
    void sincronizar(const SistemaLogistico& sys);

    // Dibuja controles interactivos del Modulo 2 en el panel lateral ImGui.
    // Retorna true si el usuario solicita saltar al Modulo 3 (Dijkstra).
    bool dibujar_panel(SistemaLogistico& sys);

    // Dibuja recta [low, mid, high], secuencia contigua de pedidos y carriles de los K repartidores
    void dibujar_canvas(SistemaLogistico& sys, Rectangle area);

private:
    int nuevo_peso = 20;
    int nuevo_destino = 5;
    int nueva_franja = 8;
    int pedido_edit_idx = 0;
};

} // namespace logistica::ui
