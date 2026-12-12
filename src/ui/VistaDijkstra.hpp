#pragma once

#include "raylib.h"
#include "core/SistemaLogistico.hpp"

namespace logistica::ui {

class VistaDijkstra {
public:
    void sincronizar(const SistemaLogistico& sys);

    // Controles interactivos de trafico, destino, filtro de repartidor y reproductor paso a paso
    void dibujar_panel(SistemaLogistico& sys);

    // Canvas Raylib: grafo urbano dirigido animado + panel en vivo de pq, dist[] y p[]
    void dibujar_canvas(SistemaLogistico& sys, Rectangle area);

private:
    int arista_sel = 0;
    int destino_sel = 11;
    int modo_ruta = 0;       // 0 = Destino individual, 1 = Rutas de un repartidor
    int repartidor_sel = 0;  // Indice 0..K-1 en resumen_despacho.despachos
};

} // namespace logistica::ui
