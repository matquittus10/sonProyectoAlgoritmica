#include "LoadBalancer.hpp"

namespace logistica {

bool BalanceadorCarga::factibilidad(const vector<int>& pesos, int K, int capacidad_max) {
    if (pesos.empty()) return true;
    if (K <= 0) return false;

    int repartidores = 1;
    int carga_actual = 0;

    for (int w : pesos) {
        if (w > capacidad_max) return false; // Ningun repartidor puede llevar un pedido mayor a C
        if (carga_actual + w > capacidad_max) {
            repartidores++;
            carga_actual = w;
            if (repartidores > K) return false;
        } else {
            carga_actual += w;
        }
    }
    return (repartidores <= K);
}

static bool factibilidad_con_traza(const vector<int>& pesos, int K, int capacidad_max,
                                   int iteracion, int izq, int der, TrazaBusquedaBinaria* traza) {
    if (!traza) {
        return BalanceadorCarga::factibilidad(pesos, K, capacidad_max);
    }

    int repartidores = 1;
    int carga_actual = 0;
    vector<int> cargas(K, 0);
    vector<vector<int>> asignacion(K);

    // Paso inicial de la iteracion
    {
        PasoBusquedaBinaria paso;
        paso.fase = FaseBB::InicioIteracion;
        paso.iteracion = iteracion;
        paso.izq = izq;
        paso.der = der;
        paso.mid = capacidad_max;
        paso.K = K;
        paso.cargas_repartidores = cargas;
        paso.asignacion_parcial = asignacion;
        paso.titulo = "Iteracion " + to_string(iteracion) + ": probando C = " + to_string(capacidad_max);
        paso.descripcion = "Rango [" + to_string(izq) + ", " + to_string(der) +
                           "] -> mid = " + to_string(capacidad_max) +
                           ". Ejecutando factibilidad(" + to_string(capacidad_max) + ") en O(M).";
        traza->pasos.push_back(move(paso));
    }

    for (int i = 0; i < (int)pesos.size(); ++i) {
        int w = pesos[i];
        bool cambio_rep = false;

        if (w > capacidad_max) {
            PasoBusquedaBinaria paso;
            paso.fase = FaseBB::ResultadoInfactible;
            paso.iteracion = iteracion;
            paso.izq = izq;
            paso.der = der;
            paso.mid = capacidad_max;
            paso.K = K;
            paso.pedido_actual = i;
            paso.repartidor_actual = repartidores - 1;
            paso.repartidores_necesarios = K + 1;
            paso.es_factible = false;
            paso.cargas_repartidores = cargas;
            paso.asignacion_parcial = asignacion;
            paso.titulo = "C = " + to_string(capacidad_max) + " es INFACTIBLE";
            paso.descripcion = "Pedido #" + to_string(i + 1) + " (peso " + to_string(w) +
                               ") excede la capacidad C=" + to_string(capacidad_max) +
                               ". Nuevo rango: izq = " + to_string(capacidad_max + 1) + ".";
            traza->pasos.push_back(move(paso));
            return false;
        }

        if (carga_actual + w > capacidad_max) {
            repartidores++;
            carga_actual = w;
            cambio_rep = true;
            if (repartidores > K) {
                PasoBusquedaBinaria paso;
                paso.fase = FaseBB::ResultadoInfactible;
                paso.iteracion = iteracion;
                paso.izq = izq;
                paso.der = der;
                paso.mid = capacidad_max;
                paso.K = K;
                paso.pedido_actual = i;
                paso.repartidor_actual = K - 1;
                paso.repartidores_necesarios = repartidores;
                paso.es_factible = false;
                paso.cargas_repartidores = cargas;
                paso.asignacion_parcial = asignacion;
                paso.titulo = "C = " + to_string(capacidad_max) + " es INFACTIBLE (> " + to_string(K) + " rep.)";
                paso.descripcion = "Pedido #" + to_string(i + 1) + " (w=" + to_string(w) +
                                   ") requeriria repartidor #" + to_string(repartidores) +
                                   " (> K=" + to_string(K) + "). Descartamos mitad izquierda: izq = mid + 1 = " +
                                   to_string(capacidad_max + 1) + ".";
                traza->pasos.push_back(move(paso));
                return false;
            }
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
        paso.mid = capacidad_max;
        paso.K = K;
        paso.pedido_actual = i;
        paso.repartidor_actual = rep_idx;
        paso.repartidores_necesarios = repartidores;
        paso.es_factible = true;
        paso.cargas_repartidores = cargas;
        paso.asignacion_parcial = asignacion;
        if (cambio_rep) {
            paso.titulo = "Pedido #" + to_string(i + 1) + " abre Repartidor " + to_string(repartidores);
            paso.descripcion = "Agregar w=" + to_string(w) + " excedia C=" + to_string(capacidad_max) +
                               ". Se asigna al Repartidor " + to_string(repartidores) +
                               " (carga actual=" + to_string(carga_actual) + ").";
        } else {
            paso.titulo = "Pedido #" + to_string(i + 1) + " -> Repartidor " + to_string(repartidores);
            paso.descripcion = "Pedido #" + to_string(i + 1) + " (w=" + to_string(w) +
                               ") cabe en Repartidor " + to_string(repartidores) +
                               " (" + to_string(carga_actual) + "/" + to_string(capacidad_max) + ").";
        }
        traza->pasos.push_back(move(paso));
    }

    // Factible
    {
        PasoBusquedaBinaria paso;
        paso.fase = FaseBB::ResultadoFactible;
        paso.iteracion = iteracion;
        paso.izq = izq;
        paso.der = der;
        paso.mid = capacidad_max;
        paso.K = K;
        paso.repartidor_actual = repartidores - 1;
        paso.repartidores_necesarios = repartidores;
        paso.es_factible = true;
        paso.cargas_repartidores = cargas;
        paso.asignacion_parcial = asignacion;
        paso.titulo = "C = " + to_string(capacidad_max) + " es FACTIBLE (" + to_string(repartidores) + "/" + to_string(K) + " rep.)";
        paso.descripcion = "Todos los pedidos caben con capacidad " + to_string(capacidad_max) +
                           " usando " + to_string(repartidores) + " <= " + to_string(K) +
                           " repartidores. Buscamos una capacidad aun menor: der = mid = " +
                           to_string(capacidad_max) + ".";
        traza->pasos.push_back(move(paso));
    }

    return true;
}

int BalanceadorCarga::obtener_respuesta(const vector<int>& pesos, int K, int* out_iteraciones,
                                        TrazaBusquedaBinaria* traza) {
    if (out_iteraciones) *out_iteraciones = 0;
    if (pesos.empty()) return 0;
    if (K <= 0) K = 1;

    // A = limite inferior del universo de soluciones: max(w_i)
    // B = limite superior del universo de soluciones: sum(w_i)
    int izq = *max_element(pesos.begin(), pesos.end());
    int der = accumulate(pesos.begin(), pesos.end(), 0);
    int iters = 0;

    if (traza) {
        *traza = TrazaBusquedaBinaria{};
        traza->low_inicial = izq;
        traza->high_inicial = der;
    }

    while (izq < der) {
        int mid = izq + (der - izq) / 2;
        iters++;
        if (factibilidad_con_traza(pesos, K, mid, iters, izq, der, traza)) {
            der = mid;
        } else {
            izq = mid + 1;
        }
    }

    if (out_iteraciones) *out_iteraciones = iters;
    if (traza) {
        traza->capacidad_optima = izq;
        traza->iteraciones_totales = iters;
    }
    return izq;
}

ResultadoBalanceo BalanceadorCarga::balancear(const vector<Pedido>& pedidos, int K,
                                              TrazaBusquedaBinaria* traza) {
    ResultadoBalanceo res;
    if (K <= 0) K = 1;
    if (traza) *traza = TrazaBusquedaBinaria{};

    if (pedidos.empty()) {
        res.lotes.resize(K);
        for (int r = 0; r < K; ++r) {
            res.lotes[r].repartidor_id = r + 1;
        }
        return res;
    }

    vector<int> pesos;
    pesos.reserve(pedidos.size());
    for (const auto& p : pedidos) {
        pesos.push_back(max(0, p.peso));
    }

    res.low_inicial = *max_element(pesos.begin(), pesos.end());
    res.high_inicial = accumulate(pesos.begin(), pesos.end(), 0);
    res.capacidad_optima = obtener_respuesta(pesos, K, &res.iteraciones, traza);

    // Reconstruccion greedy de los bloques contiguos con capacidad_optima
    res.lotes.resize(K);
    for (int r = 0; r < K; ++r) {
        res.lotes[r].repartidor_id = r + 1;
    }

    int rep_actual = 0;
    for (int i = 0; i < (int)pedidos.size(); ++i) {
        int w = pesos[i];
        if (!res.lotes[rep_actual].indices_pedidos.empty() &&
            res.lotes[rep_actual].carga_total + w > res.capacidad_optima &&
            rep_actual + 1 < K) {
            rep_actual++;
        }

        res.lotes[rep_actual].indices_pedidos.push_back(i);
        res.lotes[rep_actual].carga_total += w;

        int dest = pedidos[i].nodo_destino;
        auto& dests = res.lotes[rep_actual].destinos;
        if (find(dests.begin(), dests.end(), dest) == dests.end()) {
            dests.push_back(dest);
        }
    }

    int usados = 0;
    for (const auto& lote : res.lotes) {
        if (!lote.indices_pedidos.empty()) usados++;
    }
    res.repartidores_usados = usados;

    if (traza) {
        PasoBusquedaBinaria fin;
        fin.fase = FaseBB::SolucionFinal;
        fin.iteracion = res.iteraciones;
        fin.izq = res.capacidad_optima;
        fin.der = res.capacidad_optima;
        fin.mid = res.capacidad_optima;
        fin.K = K;
        fin.repartidores_necesarios = usados;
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
                          to_string(pedidos.size()) + " pedidos entre " + to_string(usados) +
                          " repartidores con carga maxima " + to_string(res.capacidad_optima) + ".";
        traza->pasos.push_back(move(fin));
    }

    return res;
}

} // namespace logistica
