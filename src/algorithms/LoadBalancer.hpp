#pragma once

#include <bits/stdc++.h>
#include "core/Models.hpp"
#include "animation/AnimationTrace.hpp"

namespace logistica {

using namespace std;

struct ResultadoBalanceo {
    int capacidad_optima = 0;   // Menor carga maxima posible C*
    int low_inicial = 0;        // max(w_i)
    int high_inicial = 0;       // sum(w_i)
    int iteraciones = 0;        // Cantidad de pasos de la busqueda binaria
    int repartidores_usados = 0;
    vector<LoteRepartidor> lotes;
};

class BalanceadorCarga {
public:
    // Funcion de validacion esPosible(C) en O(M):
    // Verifica si se pueden asignar bloques contiguos de pedidos usando <= K repartidores
    // sin que ningun repartidor exceda 'capacidad_max'.
    static bool factibilidad(const vector<int>& pesos, int K, int capacidad_max);

    // Busqueda binaria en el rango [A, B] = [max(w_i), sum(w_i)] - O(M log(sum w_i))
    // Basado en BusquedaBinaria.cpp (obtener_respuesta)
    static int obtener_respuesta(const vector<int>& pesos, int K, int* out_iteraciones = nullptr,
                                 TrazaBusquedaBinaria* traza = nullptr);

    // Resuelve el balanceo completo y construye los bloques contiguos por repartidor.
    // Si 'traza' != nullptr, graba cada iteracion [izq, mid, der] y el barrido greedy de factibilidad(mid).
    static ResultadoBalanceo balancear(const vector<Pedido>& pedidos, int K,
                                       TrazaBusquedaBinaria* traza = nullptr);
};

} // namespace logistica
