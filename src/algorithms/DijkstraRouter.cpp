#include "DijkstraRouter.hpp"

namespace logistica {

static string fmt_tiempo(double t) {
    if (t >= INF_DIST * 0.5) return "INF";
    ostringstream oss;
    oss << fixed << setprecision(1) << t;
    return oss.str();
}

static void grabar_paso_dijkstra(TrazaDijkstra* traza,
                                 FaseDijkstra fase,
                                 int nodo_actual,
                                 int u,
                                 int v,
                                 double peso,
                                 bool relajo,
                                 const vector<double>& dist,
                                 const vector<int>& p,
                                 const vector<bool>& visitado,
                                 const set<pair<double, int>>& pq,
                                 int proc,
                                 int rels,
                                 const string& titulo,
                                 const string& desc) {
    if (!traza) return;
    PasoDijkstra paso;
    paso.fase = fase;
    paso.nodo_actual = nodo_actual;
    paso.arista_u = u;
    paso.arista_v = v;
    paso.peso_arista = peso;
    paso.relajacion_exitosa = relajo;
    paso.dist = dist;
    paso.p = p;
    paso.visitado = visitado;
    paso.cola_pq.assign(pq.begin(), pq.end());
    paso.nodos_procesados = proc;
    paso.relajaciones = rels;
    paso.titulo = titulo;
    paso.descripcion = desc;
    traza->pasos.push_back(move(paso));
}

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

void DijkstraRouter::DIJKSTRA(int nodo, TrazaDijkstra* traza) {
    nodos_procesados = 0;
    relajaciones_exitosas = 0;
    if (traza) {
        *traza = TrazaDijkstra{};
        traza->origen = nodo;
    }
    if (num_nodos == 0 || nodo < 0 || nodo >= num_nodos) return;

    nodo_origen = nodo;
    p.assign(num_nodos, -1);
    dist.assign(num_nodos, INF_DIST);
    vector<bool> visitado(num_nodos, false);

    p[nodo] = nodo;
    dist[nodo] = 0.0;

    set<pair<double, int>> pq;
    pq.insert(make_pair(0.0, nodo));

    grabar_paso_dijkstra(traza, FaseDijkstra::Inicializar, nodo, -1, -1, 0.0, false,
                         dist, p, visitado, pq, nodos_procesados, relajaciones_exitosas,
                         "Inicio DIJKSTRA(origen=" + to_string(nodo) + ")",
                         "dist[" + to_string(nodo) + "] = 0.0, resto = INF. Se inserta (0.0, " +
                             to_string(nodo) + ") en la cola de prioridad pq.");

    while (!pq.empty()) {
        pair<double, int> par = *(pq.begin()); // Obtener el elemento menor
        double distancia = par.first;
        int actual = par.second;
        pq.erase(pq.begin()); // Eliminar al elemento menor
        visitado[actual] = true;
        nodos_procesados++;

        grabar_paso_dijkstra(traza, FaseDijkstra::ExtraerMinimo, actual, -1, -1, 0.0, false,
                             dist, p, visitado, pq, nodos_procesados, relajaciones_exitosas,
                             "Extraer minimo de pq: nodo " + to_string(actual),
                             "Se extrae nodo " + to_string(actual) + " con tiempo minimo definitivo " +
                                 fmt_tiempo(distancia) + " min. Se evaluaran sus " +
                                 to_string(G[actual].size()) + " aristas salientes.");

        // Proceso de relajar las aristas del nodo
        for (const pair<int, double>& vecino : G[actual]) {
            int nodoVecino = vecino.first;
            double peso = vecino.second;
            double nueva_dist = distancia + peso;

            // Si mejoramos la distancia
            if (nueva_dist < dist[nodoVecino] - 1e-9) {
                double dist_anterior = dist[nodoVecino];
                // Borrar la pareja anterior si ya estaba en la cola
                if (dist[nodoVecino] < INF_DIST * 0.5) {
                    pq.erase(make_pair(dist[nodoVecino], nodoVecino));
                }
                // Insertar la nueva pareja
                dist[nodoVecino] = nueva_dist;
                p[nodoVecino] = actual;
                pq.insert(make_pair(dist[nodoVecino], nodoVecino));
                relajaciones_exitosas++;

                grabar_paso_dijkstra(traza, FaseDijkstra::RelajarArista, actual, actual, nodoVecino, peso, true,
                                     dist, p, visitado, pq, nodos_procesados, relajaciones_exitosas,
                                     "Relajacion exitosa: " + to_string(actual) + " -> " + to_string(nodoVecino),
                                     fmt_tiempo(distancia) + " + " + fmt_tiempo(peso) + " = " + fmt_tiempo(nueva_dist) +
                                         " < " + fmt_tiempo(dist_anterior) + ". Se actualiza dist[" +
                                         to_string(nodoVecino) + "] y p[" + to_string(nodoVecino) + "]=" +
                                         to_string(actual) + ".");
            } else {
                grabar_paso_dijkstra(traza, FaseDijkstra::DescartarArista, actual, actual, nodoVecino, peso, false,
                                     dist, p, visitado, pq, nodos_procesados, relajaciones_exitosas,
                                     "Sin mejora: " + to_string(actual) + " -> " + to_string(nodoVecino),
                                     fmt_tiempo(distancia) + " + " + fmt_tiempo(peso) + " = " + fmt_tiempo(nueva_dist) +
                                         " >= dist[" + to_string(nodoVecino) + "]=" + fmt_tiempo(dist[nodoVecino]) +
                                         ". Se mantiene la ruta previa.");
            }
        }
    }

    grabar_paso_dijkstra(traza, FaseDijkstra::Finalizado, nodo_origen, -1, -1, 0.0, false,
                         dist, p, visitado, pq, nodos_procesados, relajaciones_exitosas,
                         "Dijkstra finalizado",
                         "Cola pq vacia. Nodos procesados: " + to_string(nodos_procesados) +
                             " | Relajaciones exitosas: " + to_string(relajaciones_exitosas) +
                             " (O((V+E) log V)). Listo para reconstruir rutas con p[].");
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
