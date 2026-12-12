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

int BalanceadorCarga::obtener_respuesta(const vector<int>& pesos, int K, int* out_iteraciones) {
    if (out_iteraciones) *out_iteraciones = 0;
    if (pesos.empty()) return 0;
    if (K <= 0) K = 1;

    // A = limite inferior del universo de soluciones: max(w_i)
    // B = limite superior del universo de soluciones: sum(w_i)
    int izq = *max_element(pesos.begin(), pesos.end());
    int der = accumulate(pesos.begin(), pesos.end(), 0);
    int iters = 0;

    while (izq < der) {
        int mid = izq + (der - izq) / 2;
        iters++;
        if (factibilidad(pesos, K, mid)) {
            der = mid;
        } else {
            izq = mid + 1;
        }
    }

    if (out_iteraciones) *out_iteraciones = iters;
    return izq;
}

ResultadoBalanceo BalanceadorCarga::balancear(const vector<Pedido>& pedidos, int K) {
    ResultadoBalanceo res;
    if (K <= 0) K = 1;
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
    res.capacidad_optima = obtener_respuesta(pesos, K, &res.iteraciones);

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
    return res;
}

} // namespace logistica
