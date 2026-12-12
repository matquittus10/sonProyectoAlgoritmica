#pragma once

#include <bits/stdc++.h>

namespace logistica {

using namespace std;

// Franja horaria para el Módulo 1 (Segment Tree)
struct FranjaHoraria {
    int id = 0;
    string etiqueta;   // Ej: "08:00"
    int pedidos = 0;   // Cantidad acumulada de pedidos en la franja
};

// Pedido individual para el Módulo 2 (Balanceo de Carga) y Módulo 3 (Despacho)
struct Pedido {
    int id = 0;
    string codigo;        // Ej: "PED-01"
    int franja_id = 0;    // Franja horaria en la que ingresó
    int peso = 0;         // Peso o tiempo estimado de entrega (w_i)
    int nodo_destino = 0; // Nodo del grafo urbano donde se entrega
    string zona;          // Etiqueta descriptiva de zona
};

// Resultado de asignación contigua por repartidor (Módulo 2)
struct LoteRepartidor {
    int repartidor_id = 0;
    vector<int> indices_pedidos; // Índices dentro del vector de pedidos
    int carga_total = 0;
    vector<int> destinos;        // Nodos destino únicos asignados
};

// Nodo del grafo urbano (Módulo 3 - Dijkstra)
struct NodoMapa {
    int id = 0;
    string nombre;
    float x = 0.5f;         // Posición normalizada [0.0, 1.0] en el canvas
    float y = 0.5f;         // Posición normalizada [0.0, 1.0] en el canvas
    bool es_almacen = false;
};

// Arista dirigida del grafo urbano con peso efectivo = distancia * factor_trafico
struct AristaMapa {
    int origen = 0;
    int destino = 0;
    double distancia = 1.0;      // Tiempo/distancia base (> 0)
    double factor_trafico = 1.0; // 1.0 = Fluido, 1.5 = Moderado, 2.2 = Congestionado

    double peso_efectivo() const {
        return distancia * factor_trafico;
    }
};

// Escenario completo que integra los 3 módulos del turno de reparto
struct EscenarioLogistico {
    string nombre;
    string descripcion;
    vector<FranjaHoraria> franjas;
    int repartidores_k = 3;
    vector<Pedido> pedidos;
    vector<NodoMapa> nodos;
    vector<AristaMapa> aristas;
    int nodo_almacen = 0;
};

} // namespace logistica
