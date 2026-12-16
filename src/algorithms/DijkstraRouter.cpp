#include "DijkstraRouter.hpp"

namespace logistica {

void DijkstraRouter::construir_grafo(int nodos, const vector<AristaMapa>& aristas) {
    num_nodos = max(0, nodos);
    G.assign(num_nodos, vector<pair<int, double>>());
    p.assign(num_nodos, -1);
    dist.assign(num_nodos, INF_DIST);
    nodos_procesados = 0;
    relajaciones_exitosas = 0;

    for (const auto& arista : aristas) {
        if (arista.origen < 0 || arista.origen >= num_nodos) continue;
        if (arista.destino < 0 || arista.destino >= num_nodos) continue;
        double peso = arista.peso_efectivo();
        if (peso <= 0.0) continue; // Dijkstra requiere pesos positivos
        G[arista.origen].push_back(make_pair(arista.destino, peso));
    }
}

void DijkstraRouter::DIJKSTRA(int nodo) {
    nodos_procesados = 0;
    relajaciones_exitosas = 0;
    if (num_nodos == 0 || nodo < 0 || nodo >= num_nodos) return;

    nodo_origen = nodo;
    p.assign(num_nodos, -1);
    dist.assign(num_nodos, INF_DIST);

    p[nodo] = nodo;
    dist[nodo] = 0.0;

    set<pair<double, int>> pq;
    pq.insert(make_pair(0.0, nodo));

    while (!pq.empty()) {
        pair<double, int> par = *(pq.begin()); // Obtener el elemento menor
        double distancia = par.first;
        int actual = par.second;
        pq.erase(pq.begin()); // Eliminar el elemento menor
        nodos_procesados++;

        // Proceso de relajar las aristas del nodo
        for (const pair<int, double>& vecino : G[actual]) {
            int nodoVecino = vecino.first;
            double peso = vecino.second;

            // Si mejoramos la distancia
            if (distancia + peso < dist[nodoVecino] - 1e-9) {
                // Borrar la pareja anterior si ya estaba en la cola
                if (dist[nodoVecino] < INF_DIST * 0.5) {
                    pq.erase(make_pair(dist[nodoVecino], nodoVecino));
                }
                // Insertar la nueva pareja
                dist[nodoVecino] = distancia + peso;
                p[nodoVecino] = actual;
                pq.insert(make_pair(dist[nodoVecino], nodoVecino));
                relajaciones_exitosas++;
            }
        }
    }
}

RutaOptima DijkstraRouter::reconstruir_camino(int destino) const {
    RutaOptima ruta;
    ruta.origen = nodo_origen;
    ruta.destino = destino;

    if (destino < 0 || destino >= num_nodos || dist[destino] >= INF_DIST * 0.5 || p[destino] == -1) {
        ruta.alcanzable = false;
        return ruta;
    }

    vector<int> camino;
    int actual = destino;
    int pasos = 0;
    while (actual != nodo_origen && actual != -1 && pasos <= num_nodos) {
        camino.push_back(actual);
        actual = p[actual];
        pasos++;
    }

    if (actual != nodo_origen) {
        ruta.alcanzable = false;
        return ruta;
    }

    camino.push_back(nodo_origen);
    reverse(camino.begin(), camino.end());

    ruta.alcanzable = true;
    ruta.tiempo_total = dist[destino];
    ruta.camino = camino;
    return ruta;
}

} // namespace logistica
