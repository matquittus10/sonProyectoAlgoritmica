#pragma once

#include <bits/stdc++.h>
#include "core/Models.hpp"
#include "algorithms/SegmentTree.hpp"
#include "algorithms/LoadBalancer.hpp"
#include "algorithms/DijkstraRouter.hpp"
#include "animation/AnimationTrace.hpp"
#include "animation/Reproductor.hpp"

namespace logistica {

using namespace std;

struct DespachoRepartidor {
    int repartidor_id = 0;
    int carga_total = 0;
    vector<int> indices_pedidos;
    vector<RutaOptima> rutas_destinos;
    double tiempo_estimado_total = 0.0;
};

struct ResumenDespacho {
    int rango_l = 0;
    int rango_r = 0;
    NodoST demanda_rango;
    int k_sugerido = 1;
    int k_utilizado = 1;
    ResultadoBalanceo balanceo;
    vector<DespachoRepartidor> despachos;
};

// Coordina el ciclo completo de un turno: Modulo 1 -> Modulo 2 -> Modulo 3 + trazas de animacion
class SistemaLogistico {
public:
    EscenarioLogistico escenario;

    // Motores algoritmicos
    SegmentTreeDemanda seg_tree;
    ResultadoBalanceo ultimo_balanceo;
    DijkstraRouter router;
    ResumenDespacho resumen_despacho;

    // Estado de ultima consulta del Modulo 1
    int rango_consulta_l = 0;
    int rango_consulta_r = 0;
    NodoST ultima_consulta_st;
    int k_sugerido = 1;

    // Trazas y reproductores independientes por modulo
    TrazaSegmentTree traza_st;
    ReproductorAnimacion player_st;

    TrazaBusquedaBinaria traza_bb;
    ReproductorAnimacion player_bb;

    TrazaDijkstra traza_dijkstra;
    ReproductorAnimacion player_dijkstra;

    void cargar_escenario(const EscenarioLogistico& nuevo_escenario);

    // Modulo 1
    NodoST ejecutar_consulta_demanda(int l, int r, bool grabar_traza = true, bool auto_play = true);
    void ejecutar_actualizacion_demanda(int franja, int delta, bool grabar_traza = true, bool auto_play = true);
    void aplicar_k_sugerido();

    // Modulo 2
    void agregar_pedido(const string& codigo, int franja_id, int peso, int nodo_destino, const string& zona);
    void eliminar_pedido(int indice);
    void eliminar_ultimo_pedido();
    void limpiar_pedidos();
    ResultadoBalanceo ejecutar_balanceo(bool grabar_traza = true, bool auto_play = true);

    // Modulo 3
    void ajustar_trafico_arista(int indice_arista, double nuevo_factor);
    void ejecutar_dijkstra(bool grabar_traza = true, bool auto_play = true);

    // Flujo integrado de punta a punta (Modulo 1 -> Modulo 2 -> Modulo 3)
    ResumenDespacho ejecutar_flujo_completo(int l_critico, int r_critico, bool usar_k_sugerido = true,
                                            bool grabar_trazas = true);

private:
    void reconstruir_resumen_despacho();
};

} // namespace logistica
