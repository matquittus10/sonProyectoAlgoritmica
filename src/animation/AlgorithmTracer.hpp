#pragma once

#include <bits/stdc++.h>
#include "algorithms/SegmentTree.hpp"
#include "algorithms/LoadBalancer.hpp"
#include "algorithms/DijkstraRouter.hpp"
#include "animation/AnimationTrace.hpp"

namespace logistica {

using namespace std;

// Genera trazas paso a paso para visualizacion sin mezclar codigo de animacion en src/algorithms/
class AlgorithmTracer {
public:
    static TrazaSegmentTree trazar_consulta_st(const SegmentTreeDemanda& seg_tree, int a, int b);
    static TrazaSegmentTree trazar_actualizacion_st(const vector<int>& valores_antes, int pos, int delta);
    static TrazaBusquedaBinaria trazar_balanceo(const vector<Pedido>& pedidos, int K);
    static TrazaDijkstra trazar_dijkstra(const DijkstraRouter& router, int origen);
};

} // namespace logistica
