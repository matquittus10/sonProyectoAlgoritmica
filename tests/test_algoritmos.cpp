#include <bits/stdc++.h>

#include "core/Escenarios.hpp"
#include "algorithms/SegmentTree.hpp"
#include "algorithms/LoadBalancer.hpp"
#include "algorithms/DijkstraRouter.hpp"

using namespace std;
using namespace logistica;

static bool aprox_igual(double a, double b, double eps = 1e-6) {
    return fabs(a - b) < eps;
}

static void verificar_todos_rangos(SegmentTreeDemanda& st, const vector<int>& esperado) {
    int n = (int)esperado.size();
    for (int l = 0; l < n; ++l) {
        int suma_real = 0;
        int max_real = 0;
        for (int r = l; r < n; ++r) {
            suma_real += esperado[r];
            max_real = max(max_real, esperado[r]);
            NodoST res = st.consulta(l, r);
            assert(res.suma == suma_real);
            assert(res.maximo == max_real);
        }
    }
}

static void test_segment_tree() {
    // 1) Caso base: N = 1
    {
        SegmentTreeDemanda st;
        st.inicializar_segment_tree({15});
        NodoST q = st.consulta(0, 0);
        assert(q.suma == 15 && q.maximo == 15);
        st.actualizar(0, -20); // Debe quedar en 0 (sin pedidos negativos)
        q = st.consulta(0, 0);
        assert(q.suma == 0 && q.maximo == 0);
    }

    // 2) N no potencia de 2 (N = 13) + multiples updates positivos y negativos
    {
        vector<int> datos = {4, 12, 7, 25, 3, 19, 30, 8, 11, 22, 5, 16, 9};
        SegmentTreeDemanda st;
        st.inicializar_segment_tree(datos);
        verificar_todos_rangos(st, datos);

        // Ingreso de pedidos (+delta)
        st.actualizar(4, +15);
        datos[4] += 15;
        st.actualizar(0, +28);
        datos[0] += 28;
        verificar_todos_rangos(st, datos);

        // Cancelaciones (-delta) y clamp en 0
        st.actualizar(6, -12);
        datos[6] -= 12;
        st.actualizar(10, -50);
        datos[10] = 0;
        verificar_todos_rangos(st, datos);

        // Rango invertido (b < a) debe normalizarse correctamente
        NodoST q1 = st.consulta(2, 7);
        NodoST q2 = st.consulta(7, 2);
        assert(q1.suma == q2.suma && q1.maximo == q2.maximo);
    }

    // 3) Validacion sobre escenario real Hora Pico
    {
        EscenarioLogistico esc = crear_escenario_hora_pico();
        vector<int> demanda;
        for (const auto& f : esc.franjas) demanda.push_back(f.pedidos);

        SegmentTreeDemanda st;
        st.inicializar_segment_tree(demanda);
        verificar_todos_rangos(st, demanda);

        // Franjas [6, 11] = 11:00 a 13:30: 24 + 31 + 38 + 42 + 35 + 26 = 196, max = 42
        NodoST pico = st.consulta(6, 11);
        assert(pico.suma == 196);
        assert(pico.maximo == 42);
        assert(st.nodos_visitados_ultima_op() > 0 && st.nodos_visitados_ultima_op() <= 20);
    }

    cout << "[OK] Pruebas Modulo 1: Segment Tree\n";
}

static void test_busqueda_binaria() {
    // 1) Caso manual conocido: {10, 20, 30, 40} con K = 2 -> optimo C* = 60 ({10,20,30} y {40})
    {
        vector<int> w = {10, 20, 30, 40};
        assert(BalanceadorCarga::factibilidad(w, 2, 60) == true);
        assert(BalanceadorCarga::factibilidad(w, 2, 59) == false);
        assert(BalanceadorCarga::obtener_respuesta(w, 2) == 60);
    }

    // 2) Casos borde: K = 1, K = M, K > M, lista vacia
    {
        vector<Pedido> peds = {
            {1, "P1", 0, 15, 1, "A"},
            {2, "P2", 0, 25, 2, "B"},
            {3, "P3", 0, 10, 3, "C"}
        };

        ResultadoBalanceo r1 = BalanceadorCarga::balancear(peds, 1);
        assert(r1.capacidad_optima == 50);
        assert(r1.repartidores_usados == 1);

        ResultadoBalanceo r3 = BalanceadorCarga::balancear(peds, 3);
        assert(r3.capacidad_optima == 25);

        ResultadoBalanceo r5 = BalanceadorCarga::balancear(peds, 5);
        assert(r5.capacidad_optima == 25);
        assert((int)r5.lotes.size() == 5);
        assert(r5.repartidores_usados <= 3);

        ResultadoBalanceo rvacio = BalanceadorCarga::balancear({}, 3);
        assert(rvacio.capacidad_optima == 0);
        assert(rvacio.repartidores_usados == 0);
    }

    // 3) Validacion de optimalidad y contiguedad sobre escenarios reales
    for (const auto& esc : {crear_escenario_hora_pico(), crear_escenario_dia_normal()}) {
        ResultadoBalanceo res = BalanceadorCarga::balancear(esc.pedidos, esc.repartidores_k);

        vector<int> pesos;
        int suma_total = 0;
        for (const auto& p : esc.pedidos) {
            pesos.push_back(p.peso);
            suma_total += p.peso;
        }

        // Debe ser factible con C* e infactible con C* - 1 (si C* > low)
        assert(BalanceadorCarga::factibilidad(pesos, esc.repartidores_k, res.capacidad_optima));
        if (res.capacidad_optima > res.low_inicial) {
            assert(!BalanceadorCarga::factibilidad(pesos, esc.repartidores_k, res.capacidad_optima - 1));
        }

        // Todos los pedidos deben aparecer exactamente una vez en orden contiguo 0..M-1
        int siguiente_idx = 0;
        int suma_asignada = 0;
        for (const auto& lote : res.lotes) {
            assert(lote.carga_total <= res.capacidad_optima);
            suma_asignada += lote.carga_total;
            for (int idx : lote.indices_pedidos) {
                assert(idx == siguiente_idx);
                siguiente_idx++;
            }
        }
        assert(siguiente_idx == (int)esc.pedidos.size());
        assert(suma_asignada == suma_total);
    }

    cout << "[OK] Pruebas Modulo 2: Busqueda Binaria en la Respuesta\n";
}

static void test_dijkstra() {
    // 1) Desvio optimo por trafico intenso + nodo inalcanzable en grafo dirigido
    {
        vector<AristaMapa> aristas = {
            {0, 2, 5.0, 3.0}, // Directa congestionada: 15.0 min
            {0, 1, 4.0, 1.0}, // Alterna paso 1: 4.0 min
            {1, 2, 4.0, 1.0}, // Alterna paso 2: 4.0 min -> total 8.0 min
            {3, 0, 2.0, 1.0}  // Dirigida hacia 0, pero 3 no es alcanzable desde 0
        };

        DijkstraRouter router;
        router.construir_grafo(4, aristas);
        router.DIJKSTRA(0);

        RutaOptima r2 = router.reconstruir_camino(2);
        assert(r2.alcanzable);
        assert(aprox_igual(r2.tiempo_total, 8.0));
        assert((r2.camino == vector<int>{0, 1, 2}));

        RutaOptima r3 = router.reconstruir_camino(3);
        assert(!r3.alcanzable);
        assert(r3.camino.empty());

        // Si se despeja el trafico en 0 -> 2 (factor 1.0 -> 5.0 min), la ruta cambia a directa
        aristas[0].factor_trafico = 1.0;
        router.construir_grafo(4, aristas);
        router.DIJKSTRA(0);

        RutaOptima r2_fluido = router.reconstruir_camino(2);
        assert(r2_fluido.alcanzable);
        assert(aprox_igual(r2_fluido.tiempo_total, 5.0));
        assert((r2_fluido.camino == vector<int>{0, 2}));
    }

    // 2) Flujo integrado completo (Modulo 1 -> Modulo 2 -> Modulo 3) en Hora Pico
    {
        EscenarioLogistico esc = crear_escenario_hora_pico();

        // Modulo 1: Monitoreo
        vector<int> demanda;
        for (const auto& f : esc.franjas) demanda.push_back(f.pedidos);
        SegmentTreeDemanda st;
        st.inicializar_segment_tree(demanda);
        int k_sugerido = st.sugerir_repartidores(6, 11);
        assert(k_sugerido >= 1);

        // Modulo 2: Balanceo
        ResultadoBalanceo bal = BalanceadorCarga::balancear(esc.pedidos, k_sugerido);
        assert(bal.capacidad_optima > 0);

        // Modulo 3: Rutas desde Almacen Central (0) para cada destino asignado
        DijkstraRouter router;
        router.construir_grafo((int)esc.nodos.size(), esc.aristas);
        router.DIJKSTRA(esc.nodo_almacen);

        for (const auto& lote : bal.lotes) {
            for (int dest : lote.destinos) {
                RutaOptima ruta = router.reconstruir_camino(dest);
                assert(ruta.alcanzable);
                assert(!ruta.camino.empty());
                assert(ruta.camino.front() == esc.nodo_almacen);
                assert(ruta.camino.back() == dest);
                assert(ruta.tiempo_total > 0.0);
            }
        }
    }

    cout << "[OK] Pruebas Modulo 3: Dijkstra con Trafico + Flujo Integrado\n";
}

int main() {
    test_segment_tree();
    test_busqueda_binaria();
    test_dijkstra();
    cout << "Todas las pruebas unitarias pasaron exitosamente.\n";
    return 0;
}
