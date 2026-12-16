#include "SistemaLogistico.hpp"
#include "animation/AlgorithmTracer.hpp"

namespace logistica {

void SistemaLogistico::cargar_escenario(const EscenarioLogistico& nuevo_escenario) {
    escenario = nuevo_escenario;

    vector<int> demanda;
    demanda.reserve(escenario.franjas.size());
    for (const auto& f : escenario.franjas) {
        demanda.push_back(f.pedidos);
    }
    seg_tree.inicializar_segment_tree(demanda);

    int n = (int)escenario.franjas.size();
    rango_consulta_l = (n >= 12) ? 6 : 0;
    rango_consulta_r = (n >= 12) ? 11 : max(0, n - 1);

    // Ejecutar pipeline inicial sin auto-play para tener datos y trazas listos desde el inicio
    ejecutar_flujo_completo(rango_consulta_l, rango_consulta_r, false, true);
    player_st.ir_al_final();
    player_bb.ir_al_final();
    player_dijkstra.ir_al_final();
}

NodoST SistemaLogistico::ejecutar_consulta_demanda(int l, int r, bool grabar_traza, bool auto_play) {
    int n = seg_tree.size();
    if (n == 0) return NodoST{0, 0};
    if (l > r) swap(l, r);
    l = max(0, min(l, n - 1));
    r = max(0, min(r, n - 1));

    rango_consulta_l = l;
    rango_consulta_r = r;

    ultima_consulta_st = seg_tree.consulta(l, r);
    k_sugerido = seg_tree.sugerir_repartidores(l, r);

    if (grabar_traza) {
        traza_st = AlgorithmTracer::trazar_consulta_st(seg_tree, l, r);
        player_st.cargar((int)traza_st.pasos.size(), auto_play);
    }
    reconstruir_resumen_despacho();
    return ultima_consulta_st;
}

void SistemaLogistico::ejecutar_actualizacion_demanda(int franja, int delta, bool grabar_traza, bool auto_play) {
    if (franja < 0 || franja >= (int)escenario.franjas.size()) return;

    vector<int> valores_antes;
    if (grabar_traza) {
        valores_antes = seg_tree.valores();
    }

    seg_tree.actualizar(franja, delta);
    escenario.franjas[franja].pedidos = seg_tree.valores()[franja];

    ultima_consulta_st = seg_tree.consulta(rango_consulta_l, rango_consulta_r);
    k_sugerido = seg_tree.sugerir_repartidores(rango_consulta_l, rango_consulta_r);

    if (grabar_traza) {
        traza_st = AlgorithmTracer::trazar_actualizacion_st(valores_antes, franja, delta);
        player_st.cargar((int)traza_st.pasos.size(), auto_play);
    }
    reconstruir_resumen_despacho();
}

void SistemaLogistico::aplicar_k_sugerido() {
    escenario.repartidores_k = max(1, k_sugerido);
}

void SistemaLogistico::agregar_pedido(const string& codigo, int franja_id, int peso,
                                      int nodo_destino, const string& zona) {
    int nuevo_id = escenario.pedidos.empty() ? 1 : (escenario.pedidos.back().id + 1);
    int n_nodos = max(1, (int)escenario.nodos.size());
    int dest_seguro = max(0, min(nodo_destino, n_nodos - 1));
    int franja_segura = escenario.franjas.empty()
                            ? 0
                            : max(0, min(franja_id, (int)escenario.franjas.size() - 1));

    escenario.pedidos.push_back({nuevo_id, codigo, franja_segura, max(1, peso), dest_seguro, zona});

    // Mantener coherencia con el Segment Tree al ingresar un nuevo pedido
    if (!escenario.franjas.empty()) {
        seg_tree.actualizar(franja_segura, +1);
        escenario.franjas[franja_segura].pedidos = seg_tree.valores()[franja_segura];
        ultima_consulta_st = seg_tree.consulta(rango_consulta_l, rango_consulta_r);
        k_sugerido = seg_tree.sugerir_repartidores(rango_consulta_l, rango_consulta_r);
    }
}

void SistemaLogistico::eliminar_pedido(int indice) {
    if (indice < 0 || indice >= (int)escenario.pedidos.size()) return;
    int franja_id = escenario.pedidos[indice].franja_id;
    escenario.pedidos.erase(escenario.pedidos.begin() + indice);

    if (franja_id >= 0 && franja_id < (int)escenario.franjas.size()) {
        seg_tree.actualizar(franja_id, -1);
        escenario.franjas[franja_id].pedidos = seg_tree.valores()[franja_id];
        ultima_consulta_st = seg_tree.consulta(rango_consulta_l, rango_consulta_r);
        k_sugerido = seg_tree.sugerir_repartidores(rango_consulta_l, rango_consulta_r);
    }
}

void SistemaLogistico::eliminar_ultimo_pedido() {
    if (escenario.pedidos.empty()) return;
    eliminar_pedido((int)escenario.pedidos.size() - 1);
}

void SistemaLogistico::limpiar_pedidos() {
    escenario.pedidos.clear();
}

ResultadoBalanceo SistemaLogistico::ejecutar_balanceo(bool grabar_traza, bool auto_play) {
    escenario.repartidores_k = max(1, escenario.repartidores_k);
    ultimo_balanceo = BalanceadorCarga::balancear(escenario.pedidos, escenario.repartidores_k);
    if (grabar_traza) {
        traza_bb = AlgorithmTracer::trazar_balanceo(escenario.pedidos, escenario.repartidores_k);
        player_bb.cargar((int)traza_bb.pasos.size(), auto_play);
    }
    reconstruir_resumen_despacho();
    return ultimo_balanceo;
}

void SistemaLogistico::ajustar_trafico_arista(int indice_arista, double nuevo_factor) {
    if (indice_arista < 0 || indice_arista >= (int)escenario.aristas.size()) return;
    escenario.aristas[indice_arista].factor_trafico = max(0.5, min(nuevo_factor, 4.0));
}

void SistemaLogistico::ejecutar_dijkstra(bool grabar_traza, bool auto_play) {
    router.construir_grafo((int)escenario.nodos.size(), escenario.aristas);
    router.DIJKSTRA(escenario.nodo_almacen);
    if (grabar_traza) {
        traza_dijkstra = AlgorithmTracer::trazar_dijkstra(router, escenario.nodo_almacen);
        player_dijkstra.cargar((int)traza_dijkstra.pasos.size(), auto_play);
    }
    reconstruir_resumen_despacho();
}

ResumenDespacho SistemaLogistico::ejecutar_flujo_completo(int l_critico, int r_critico,
                                                          bool usar_k_sugerido, bool grabar_trazas) {
    ejecutar_consulta_demanda(l_critico, r_critico, grabar_trazas, false);
    if (usar_k_sugerido) {
        aplicar_k_sugerido();
    }
    ejecutar_balanceo(grabar_trazas, false);
    ejecutar_dijkstra(grabar_trazas, false);
    return resumen_despacho;
}

void SistemaLogistico::reconstruir_resumen_despacho() {
    resumen_despacho = ResumenDespacho{};
    resumen_despacho.rango_l = rango_consulta_l;
    resumen_despacho.rango_r = rango_consulta_r;
    resumen_despacho.demanda_rango = ultima_consulta_st;
    resumen_despacho.k_sugerido = k_sugerido;
    resumen_despacho.k_utilizado = escenario.repartidores_k;
    resumen_despacho.balanceo = ultimo_balanceo;

    for (const auto& lote : ultimo_balanceo.lotes) {
        DespachoRepartidor desp;
        desp.repartidor_id = lote.repartidor_id;
        desp.carga_total = lote.carga_total;
        desp.indices_pedidos = lote.indices_pedidos;

        double total_min = 0.0;
        for (int dest : lote.destinos) {
            RutaOptima ruta = router.reconstruir_camino(dest);
            if (ruta.alcanzable) {
                total_min += ruta.tiempo_total;
            }
            desp.rutas_destinos.push_back(move(ruta));
        }
        desp.tiempo_estimado_total = total_min;
        resumen_despacho.despachos.push_back(move(desp));
    }
}

} // namespace logistica
