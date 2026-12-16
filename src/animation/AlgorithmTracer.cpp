#include "AlgorithmTracer.hpp"

namespace logistica {

namespace {

// ======================== HELPERS SEGMENT TREE ========================

NodoSTSnapshot unir_snap(const NodoSTSnapshot& izq, const NodoSTSnapshot& der) {
    return {izq.suma + der.suma, max(izq.maximo, der.maximo)};
}

void construir_arbol_snap(const vector<int>& v, vector<NodoSTSnapshot>& st, int nodo, int izq, int der) {
    if (izq == der) {
        st[nodo] = {v[izq], v[izq]};
        return;
    }
    int medio = (izq + der) / 2;
    construir_arbol_snap(v, st, nodo * 2, izq, medio);
    construir_arbol_snap(v, st, nodo * 2 + 1, medio + 1, der);
    st[nodo] = unir_snap(st[nodo * 2], st[nodo * 2 + 1]);
}

void push_paso_st(TrazaSegmentTree& traza,
                  const vector<int>& v,
                  const vector<NodoSTSnapshot>& st,
                  const vector<EstadoNodoST>& estados,
                  bool es_act,
                  int nodo,
                  int izq,
                  int der,
                  int a,
                  int b,
                  int pos_obj,
                  const NodoSTSnapshot& parcial,
                  int visitados,
                  const string& titulo,
                  const string& desc) {
    PasoSegmentTree paso;
    paso.titulo = titulo;
    paso.descripcion = desc;
    paso.es_actualizacion = es_act;
    paso.nodo_actual = nodo;
    paso.rango_izq = izq;
    paso.rango_der = der;
    paso.consulta_a = a;
    paso.consulta_b = b;
    paso.pos_objetivo = pos_obj;
    paso.valores_franjas = v;
    paso.arbol = st;
    paso.estados_nodos = estados;
    paso.resultado_parcial = parcial;
    paso.nodos_visitados = visitados;
    traza.pasos.push_back(move(paso));
}

NodoSTSnapshot trazar_consulta_rec(int a, int b, int nodo, int izq, int der,
                                   const vector<int>& v,
                                   const vector<NodoSTSnapshot>& st,
                                   vector<EstadoNodoST>& estados,
                                   NodoSTSnapshot& acumulado,
                                   int& visitados,
                                   TrazaSegmentTree& traza) {
    visitados++;

    if (der < a || b < izq) {
        estados[nodo] = EstadoNodoST::Descartado;
        push_paso_st(traza, v, st, estados, false, nodo, izq, der, a, b, -1, acumulado, visitados,
                     "Nodo " + to_string(nodo) + " [" + to_string(izq) + "," + to_string(der) + "] descartado",
                     "Fuera del rango consultado [" + to_string(a) + "," + to_string(b) + "]. Se poda y retorna (0, 0).");
        return {0, 0};
    }

    if (a <= izq && der <= b) {
        acumulado = unir_snap(acumulado, st[nodo]);
        estados[nodo] = EstadoNodoST::Incluido;
        push_paso_st(traza, v, st, estados, false, nodo, izq, der, a, b, -1, acumulado, visitados,
                     "Nodo " + to_string(nodo) + " [" + to_string(izq) + "," + to_string(der) + "] incluido",
                     "Contenido totalmente en [" + to_string(a) + "," + to_string(b) + "]. Aporta suma=" +
                         to_string(st[nodo].suma) + ", max=" + to_string(st[nodo].maximo) + ".");
        return st[nodo];
    }

    estados[nodo] = EstadoNodoST::Parcial;
    push_paso_st(traza, v, st, estados, false, nodo, izq, der, a, b, -1, acumulado, visitados,
                 "Nodo " + to_string(nodo) + " [" + to_string(izq) + "," + to_string(der) + "] solape parcial",
                 "Se solapa parcialmente con [" + to_string(a) + "," + to_string(b) +
                     "]. Desciende a hijo izq (" + to_string(nodo * 2) + ") y der (" + to_string(nodo * 2 + 1) + ").");

    int medio = (izq + der) / 2;
    NodoSTSnapshot r_izq = trazar_consulta_rec(a, b, nodo * 2, izq, medio, v, st, estados, acumulado, visitados, traza);
    NodoSTSnapshot r_der = trazar_consulta_rec(a, b, nodo * 2 + 1, medio + 1, der, v, st, estados, acumulado, visitados, traza);
    return unir_snap(r_izq, r_der);
}

void trazar_update_rec(int pos, int valor, int nodo, int izq, int der,
                       vector<int>& v,
                       vector<NodoSTSnapshot>& st,
                       vector<EstadoNodoST>& estados,
                       int& visitados,
                       TrazaSegmentTree& traza) {
    visitados++;

    if (izq == der) {
        int anterior = v[izq];
        v[izq] = valor;
        st[nodo] = {valor, valor};
        estados[nodo] = EstadoNodoST::Actualizado;
        push_paso_st(traza, v, st, estados, true, nodo, izq, der, pos, pos, pos, st[nodo], visitados,
                     "Hoja " + to_string(nodo) + " [franja " + to_string(pos) + "] actualizada",
                     "Valor en franja " + to_string(pos) + " cambia de " + to_string(anterior) +
                         " a " + to_string(valor) + ". Ahora se propagara hacia la raiz.");
        return;
    }

    int medio = (izq + der) / 2;
    estados[nodo] = EstadoNodoST::Actualizando;
    string lado = (pos <= medio) ? "izquierdo" : "derecho";
    push_paso_st(traza, v, st, estados, true, nodo, izq, der, pos, pos, pos, st[nodo], visitados,
                 "Descendiendo por nodo " + to_string(nodo) + " [" + to_string(izq) + "," + to_string(der) + "]",
                 "La franja " + to_string(pos) + " pertenece al hijo " + lado + " (medio=" + to_string(medio) + ").");

    if (pos <= medio) {
        trazar_update_rec(pos, valor, nodo * 2, izq, medio, v, st, estados, visitados, traza);
    } else {
        trazar_update_rec(pos, valor, nodo * 2 + 1, medio + 1, der, v, st, estados, visitados, traza);
    }

    st[nodo] = unir_snap(st[nodo * 2], st[nodo * 2 + 1]);
    estados[nodo] = EstadoNodoST::Actualizado;
    push_paso_st(traza, v, st, estados, true, nodo, izq, der, pos, pos, pos, st[nodo], visitados,
                 "Recalculando padre " + to_string(nodo) + " [" + to_string(izq) + "," + to_string(der) + "]",
                 "Se combinan hijos (" + to_string(nodo * 2) + " y " + to_string(nodo * 2 + 1) +
                     "): suma=" + to_string(st[nodo].suma) + ", max=" + to_string(st[nodo].maximo) + ".");
}

// ======================== HELPERS DIJKSTRA ========================

string fmt_tiempo(double t) {
    if (t >= INF_DIST * 0.5) return "INF";
    ostringstream oss;
    oss << fixed << setprecision(1) << t;
    return oss.str();
}

void push_paso_dijkstra(TrazaDijkstra& traza,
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
    traza.pasos.push_back(move(paso));
}

} // namespace

// ======================== METODOS PUBLICOS ========================

TrazaSegmentTree AlgorithmTracer::trazar_consulta_st(const SegmentTreeDemanda& seg_tree, int a, int b) {
    TrazaSegmentTree traza;
    traza.es_actualizacion = false;
    int N = seg_tree.size();
    if (N == 0) return traza;

    if (a > b) swap(a, b);
    a = max(0, a);
    b = min(N - 1, b);
    if (a > b) return traza;

    const auto& v = seg_tree.valores();
    const auto& arbol_src = seg_tree.arbol();
    vector<NodoSTSnapshot> st(arbol_src.size());
    for (size_t i = 0; i < arbol_src.size(); ++i) {
        st[i] = {arbol_src[i].suma, arbol_src[i].maximo};
    }

    vector<EstadoNodoST> estados(st.size(), EstadoNodoST::Inactivo);
    NodoSTSnapshot acumulado{0, 0};
    int visitados = 0;

    push_paso_st(traza, v, st, estados, false, 1, 0, N - 1, a, b, -1, acumulado, visitados,
                 "Inicio query(" + to_string(a) + ", " + to_string(b) + ")",
                 "Consultando suma total y pico maximo de demanda en el intervalo [" +
                     to_string(a) + ", " + to_string(b) + "] desde la raiz (nodo 1).");

    NodoSTSnapshot res = trazar_consulta_rec(a, b, 1, 0, N - 1, v, st, estados, acumulado, visitados, traza);
    traza.resultado_final = res;

    push_paso_st(traza, v, st, estados, false, 1, 0, N - 1, a, b, -1, res, visitados,
                 "Resultado final query(" + to_string(a) + ", " + to_string(b) + ")",
                 "Total acumulado = " + to_string(res.suma) + " pedidos | Pico maximo = " +
                     to_string(res.maximo) + " | Nodos visitados = " + to_string(visitados) + " (O(log N)).");
    return traza;
}

TrazaSegmentTree AlgorithmTracer::trazar_actualizacion_st(const vector<int>& valores_antes, int pos, int delta) {
    TrazaSegmentTree traza;
    traza.es_actualizacion = true;
    int N = (int)valores_antes.size();
    if (N == 0 || pos < 0 || pos >= N) return traza;

    vector<int> v = valores_antes;
    for (int& x : v) {
        if (x < 0) x = 0;
    }
    vector<NodoSTSnapshot> st(N * 4, {0, 0});
    construir_arbol_snap(v, st, 1, 0, N - 1);

    int val_seguro = max(0, v[pos] + delta);
    vector<EstadoNodoST> estados(st.size(), EstadoNodoST::Inactivo);
    int visitados = 0;

    push_paso_st(traza, v, st, estados, true, 1, 0, N - 1, pos, pos, pos, st[1], visitados,
                 "Inicio update(franja=" + to_string(pos) + ", nuevo=" + to_string(val_seguro) + ")",
                 "Bajando una sola rama desde la raiz hasta la hoja " + to_string(pos) + " en O(log N).");

    trazar_update_rec(pos, val_seguro, 1, 0, N - 1, v, st, estados, visitados, traza);
    traza.resultado_final = st[1];

    push_paso_st(traza, v, st, estados, true, 1, 0, N - 1, pos, pos, pos, st[1], visitados,
                 "Actualizacion completada",
                 "Arbol actualizado tocando solo " + to_string(visitados) +
                     " nodos (altura O(log N)). Total global=" + to_string(st[1].suma) +
                     ", pico global=" + to_string(st[1].maximo) + ".");
    return traza;
}

TrazaBusquedaBinaria AlgorithmTracer::trazar_balanceo(const vector<Pedido>& pedidos, int K) {
    TrazaBusquedaBinaria traza;
    if (K <= 0) K = 1;
    if (pedidos.empty()) return traza;

    vector<int> pesos;
    pesos.reserve(pedidos.size());
    for (const auto& p : pedidos) {
        pesos.push_back(max(0, p.peso));
    }

    int izq = *max_element(pesos.begin(), pesos.end());
    int der = accumulate(pesos.begin(), pesos.end(), 0);
    traza.low_inicial = izq;
    traza.high_inicial = der;

    int iteracion = 0;
    while (izq < der) {
        int mid = izq + (der - izq) / 2;
        iteracion++;

        int repartidores = 1;
        int carga_actual = 0;
        vector<int> cargas(K, 0);
        vector<vector<int>> asignacion(K);
        bool factible = true;

        {
            PasoBusquedaBinaria paso;
            paso.fase = FaseBB::InicioIteracion;
            paso.iteracion = iteracion;
            paso.izq = izq;
            paso.der = der;
            paso.mid = mid;
            paso.K = K;
            paso.cargas_repartidores = cargas;
            paso.asignacion_parcial = asignacion;
            paso.titulo = "Iteracion " + to_string(iteracion) + ": probando C = " + to_string(mid);
            paso.descripcion = "Rango [" + to_string(izq) + ", " + to_string(der) +
                               "] -> mid = " + to_string(mid) +
                               ". Ejecutando factibilidad(" + to_string(mid) + ") en O(M).";
            traza.pasos.push_back(move(paso));
        }

        for (int i = 0; i < (int)pesos.size(); ++i) {
            int w = pesos[i];
            bool cambio_rep = false;

            if (w > mid || (carga_actual + w > mid && repartidores + 1 > K)) {
                factible = false;
                int rep_req = (w > mid) ? (K + 1) : (repartidores + 1);
                PasoBusquedaBinaria paso;
                paso.fase = FaseBB::ResultadoInfactible;
                paso.iteracion = iteracion;
                paso.izq = izq;
                paso.der = der;
                paso.mid = mid;
                paso.K = K;
                paso.pedido_actual = i;
                paso.repartidor_actual = K - 1;
                paso.repartidores_necesarios = rep_req;
                paso.es_factible = false;
                paso.cargas_repartidores = cargas;
                paso.asignacion_parcial = asignacion;
                paso.titulo = "C = " + to_string(mid) + " es INFACTIBLE (> " + to_string(K) + " rep.)";
                paso.descripcion = "Pedido #" + to_string(i + 1) + " (w=" + to_string(w) +
                                   ") requeriria repartidor #" + to_string(rep_req) +
                                   " (> K=" + to_string(K) + "). Descartamos mitad izquierda: izq = mid + 1 = " +
                                   to_string(mid + 1) + ".";
                traza.pasos.push_back(move(paso));
                break;
            }

            if (carga_actual + w > mid) {
                repartidores++;
                carga_actual = w;
                cambio_rep = true;
            } else {
                carga_actual += w;
            }

            int rep_idx = repartidores - 1;
            cargas[rep_idx] = carga_actual;
            asignacion[rep_idx].push_back(i);

            PasoBusquedaBinaria paso;
            paso.fase = cambio_rep ? FaseBB::CambioRepartidor : FaseBB::EvaluandoPedido;
            paso.iteracion = iteracion;
            paso.izq = izq;
            paso.der = der;
            paso.mid = mid;
            paso.K = K;
            paso.pedido_actual = i;
            paso.repartidor_actual = rep_idx;
            paso.repartidores_necesarios = repartidores;
            paso.es_factible = true;
            paso.cargas_repartidores = cargas;
            paso.asignacion_parcial = asignacion;
            if (cambio_rep) {
                paso.titulo = "Pedido #" + to_string(i + 1) + " abre Repartidor " + to_string(repartidores);
                paso.descripcion = "Agregar w=" + to_string(w) + " excedia C=" + to_string(mid) +
                                   ". Se asigna al Repartidor " + to_string(repartidores) +
                                   " (carga actual=" + to_string(carga_actual) + ").";
            } else {
                paso.titulo = "Pedido #" + to_string(i + 1) + " -> Repartidor " + to_string(repartidores);
                paso.descripcion = "Pedido #" + to_string(i + 1) + " (w=" + to_string(w) +
                                   ") cabe en Repartidor " + to_string(repartidores) +
                                   " (" + to_string(carga_actual) + "/" + to_string(mid) + ").";
            }
            traza.pasos.push_back(move(paso));
        }

        if (factible) {
            PasoBusquedaBinaria paso;
            paso.fase = FaseBB::ResultadoFactible;
            paso.iteracion = iteracion;
            paso.izq = izq;
            paso.der = der;
            paso.mid = mid;
            paso.K = K;
            paso.repartidor_actual = repartidores - 1;
            paso.repartidores_necesarios = repartidores;
            paso.es_factible = true;
            paso.cargas_repartidores = cargas;
            paso.asignacion_parcial = asignacion;
            paso.titulo = "C = " + to_string(mid) + " es FACTIBLE (" + to_string(repartidores) + "/" + to_string(K) + " rep.)";
            paso.descripcion = "Todos los pedidos caben con capacidad " + to_string(mid) +
                               " usando " + to_string(repartidores) + " <= " + to_string(K) +
                               " repartidores. Buscamos una capacidad aun menor: der = mid = " +
                               to_string(mid) + ".";
            traza.pasos.push_back(move(paso));
            der = mid;
        } else {
            izq = mid + 1;
        }
    }

    // Construccion final usando el algoritmo puro para garantizar coherencia exacta
    ResultadoBalanceo res = BalanceadorCarga::balancear(pedidos, K);
    traza.capacidad_optima = res.capacidad_optima;
    traza.iteraciones_totales = res.iteraciones;

    PasoBusquedaBinaria fin;
    fin.fase = FaseBB::SolucionFinal;
    fin.iteracion = res.iteraciones;
    fin.izq = res.capacidad_optima;
    fin.der = res.capacidad_optima;
    fin.mid = res.capacidad_optima;
    fin.K = K;
    fin.repartidores_necesarios = res.repartidores_usados;
    fin.es_factible = true;
    fin.cargas_repartidores.resize(K, 0);
    fin.asignacion_parcial.resize(K);
    for (int r = 0; r < K; ++r) {
        fin.cargas_repartidores[r] = res.lotes[r].carga_total;
        fin.asignacion_parcial[r] = res.lotes[r].indices_pedidos;
    }
    fin.titulo = "Solucion optima encontrada: C* = " + to_string(res.capacidad_optima);
    fin.descripcion = "Convergio en " + to_string(res.iteraciones) +
                      " iteraciones (O(M log sum w_i)). Se asignaron " +
                      to_string(pedidos.size()) + " pedidos entre " + to_string(res.repartidores_usados) +
                      " repartidores con carga maxima " + to_string(res.capacidad_optima) + ".";
    traza.pasos.push_back(move(fin));
    return traza;
}

TrazaDijkstra AlgorithmTracer::trazar_dijkstra(const DijkstraRouter& router, int origen) {
    TrazaDijkstra traza;
    traza.origen = origen;

    int num_nodos = router.total_nodos();
    if (num_nodos == 0 || origen < 0 || origen >= num_nodos) return traza;

    const auto& G = router.grafo();
    vector<int> p(num_nodos, -1);
    vector<double> dist(num_nodos, INF_DIST);
    vector<bool> visitado(num_nodos, false);
    int nodos_procesados = 0;
    int relajaciones_exitosas = 0;

    p[origen] = origen;
    dist[origen] = 0.0;

    set<pair<double, int>> pq;
    pq.insert(make_pair(0.0, origen));

    push_paso_dijkstra(traza, FaseDijkstra::Inicializar, origen, -1, -1, 0.0, false,
                       dist, p, visitado, pq, nodos_procesados, relajaciones_exitosas,
                       "Inicio DIJKSTRA(origen=" + to_string(origen) + ")",
                       "dist[" + to_string(origen) + "] = 0.0, resto = INF. Se inserta (0.0, " +
                           to_string(origen) + ") en la cola de prioridad pq.");

    while (!pq.empty()) {
        pair<double, int> par = *(pq.begin());
        double distancia = par.first;
        int actual = par.second;
        pq.erase(pq.begin());
        visitado[actual] = true;
        nodos_procesados++;

        push_paso_dijkstra(traza, FaseDijkstra::ExtraerMinimo, actual, -1, -1, 0.0, false,
                           dist, p, visitado, pq, nodos_procesados, relajaciones_exitosas,
                           "Extraer minimo de pq: nodo " + to_string(actual),
                           "Se extrae nodo " + to_string(actual) + " con tiempo minimo definitivo " +
                               fmt_tiempo(distancia) + " min. Se evaluaran sus " +
                               to_string(G[actual].size()) + " aristas salientes.");

        for (const pair<int, double>& vecino : G[actual]) {
            int nodoVecino = vecino.first;
            double peso = vecino.second;
            double nueva_dist = distancia + peso;

            if (nueva_dist < dist[nodoVecino] - 1e-9) {
                double dist_anterior = dist[nodoVecino];
                if (dist[nodoVecino] < INF_DIST * 0.5) {
                    pq.erase(make_pair(dist[nodoVecino], nodoVecino));
                }
                dist[nodoVecino] = nueva_dist;
                p[nodoVecino] = actual;
                pq.insert(make_pair(dist[nodoVecino], nodoVecino));
                relajaciones_exitosas++;

                push_paso_dijkstra(traza, FaseDijkstra::RelajarArista, actual, actual, nodoVecino, peso, true,
                                   dist, p, visitado, pq, nodos_procesados, relajaciones_exitosas,
                                   "Relajacion exitosa: " + to_string(actual) + " -> " + to_string(nodoVecino),
                                   fmt_tiempo(distancia) + " + " + fmt_tiempo(peso) + " = " + fmt_tiempo(nueva_dist) +
                                       " < " + fmt_tiempo(dist_anterior) + ". Se actualiza dist[" +
                                       to_string(nodoVecino) + "] y p[" + to_string(nodoVecino) + "]=" +
                                       to_string(actual) + ".");
            } else {
                push_paso_dijkstra(traza, FaseDijkstra::DescartarArista, actual, actual, nodoVecino, peso, false,
                                   dist, p, visitado, pq, nodos_procesados, relajaciones_exitosas,
                                   "Sin mejora: " + to_string(actual) + " -> " + to_string(nodoVecino),
                                   fmt_tiempo(distancia) + " + " + fmt_tiempo(peso) + " = " + fmt_tiempo(nueva_dist) +
                                       " >= dist[" + to_string(nodoVecino) + "]=" + fmt_tiempo(dist[nodoVecino]) +
                                       ". Se mantiene la ruta previa.");
            }
        }
    }

    push_paso_dijkstra(traza, FaseDijkstra::Finalizado, origen, -1, -1, 0.0, false,
                       dist, p, visitado, pq, nodos_procesados, relajaciones_exitosas,
                       "Dijkstra finalizado",
                       "Cola pq vacia. Nodos procesados: " + to_string(nodos_procesados) +
                           " | Relajaciones exitosas: " + to_string(relajaciones_exitosas) +
                           " (O((V+E) log V)). Listo para reconstruir rutas con p[].");
    return traza;
}

} // namespace logistica
