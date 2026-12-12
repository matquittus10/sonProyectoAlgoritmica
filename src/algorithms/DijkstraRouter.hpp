#pragma once

#include <bits/stdc++.h>
#include "core/Models.hpp"
#include "animation/AnimationTrace.hpp"

namespace logistica {

using namespace std;

constexpr double INF_DIST = 1e18;

struct RutaOptima {
    int origen = 0;
    int destino = 0;
    bool alcanzable = false;
    double tiempo_total = 0.0;
    vector<int> camino; // Secuencia de nodos desde origen hasta destino
};

class DijkstraRouter {
public:
    DijkstraRouter() = default;

    // Construye el grafo dirigido G con peso positivo t = distancia * factor_trafico
    void construir_grafo(int nodos, const vector<AristaMapa>& aristas);

    // Ejecuta Dijkstra desde 'nodo' usando set<pair<double,int>> pq (igual que Clase08-Dijkstra.cpp)
    // Complejidad: O((V + E) log V)
    // Si 'traza' != nullptr, graba extracciones del min-heap, relajaciones y estado de dist[]/p[]/pq.
    void DIJKSTRA(int nodo, TrazaDijkstra* traza = nullptr);

    // Reconstruye el camino minimo hacia 'destino' mediante el arreglo de predecesores p[]
    RutaOptima reconstruir_camino(int destino) const;

    int total_nodos() const { return num_nodos; }
    int origen_actual() const { return nodo_origen; }
    const vector<vector<pair<int, double>>>& grafo() const { return G; }
    const vector<double>& distancias() const { return dist; }
    const vector<int>& predecesores() const { return p; }
    int obtener_nodos_procesados() const { return nodos_procesados; }
    int obtener_relajaciones() const { return relajaciones_exitosas; }

private:
    int num_nodos = 0;
    int nodo_origen = 0;
    vector<vector<pair<int, double>>> G; // Lista de adyacencia: (nodoVecino, peso_efectivo)
    vector<int> p;                       // Arreglo de padres/predecesores
    vector<double> dist;                 // Distancia minima desde nodo_origen
    int nodos_procesados = 0;
    int relajaciones_exitosas = 0;
};

} // namespace logistica
