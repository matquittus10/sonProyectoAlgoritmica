#pragma once

#include <bits/stdc++.h>
#include "animation/AnimationTrace.hpp"

namespace logistica {

using namespace std;

// Cada nodo del Segment Tree guarda la suma total y el pico maximo en su rango [izq, der]
struct NodoST {
    int suma = 0;
    int maximo = 0;
};

class SegmentTreeDemanda {
public:
    SegmentTreeDemanda() = default;

    // Construye el Segment Tree a partir de las franjas horarias iniciales - O(N)
    void inicializar_segment_tree(const vector<int>& datos);

    // Consulta suma total y pico maximo en el rango cerrado [a, b] - O(log N)
    // Si 'traza' != nullptr, graba cada nodo visitado/descartado/incluido para animacion.
    NodoST consulta(int a, int b, TrazaSegmentTree* traza = nullptr);

    // Incrementa o decrementa los pedidos en la franja 'pos' (delta positivo o negativo) - O(log N)
    void actualizar(int pos, int delta, TrazaSegmentTree* traza = nullptr);

    // Establece directamente el valor de pedidos en la franja 'pos' - O(log N)
    void establecer(int pos, int valor, TrazaSegmentTree* traza = nullptr);

    // Sugiere cantidad de repartidores K a partir de la consulta en [a, b]
    int sugerir_repartidores(int a, int b, int capacidad_ref_por_repartidor = 50);

    int size() const { return N; }
    const vector<int>& valores() const { return v; }
    const vector<NodoST>& arbol() const { return st; }
    int nodos_visitados_ultima_op() const { return ultimo_nodos_visitados; }

private:
    int N = 0;
    vector<int> v;
    vector<NodoST> st; // 1-indexado, tamano 4 * N (igual que segment_tree.cpp)
    int ultimo_nodos_visitados = 0;

    static NodoST unir(const NodoST& izq, const NodoST& der);
    vector<NodoSTSnapshot> exportar_arbol() const;
    void registrar_paso(TrazaSegmentTree* traza,
                        vector<EstadoNodoST>& estados,
                        bool es_act,
                        int nodo,
                        int izq,
                        int der,
                        int a,
                        int b,
                        int pos_obj,
                        const NodoST& parcial,
                        const string& titulo,
                        const string& desc) const;

    void crear_segment_tree(int nodo, int izq, int der);
    NodoST consulta_rec(int a, int b, int nodo, int izq, int der,
                        TrazaSegmentTree* traza, vector<EstadoNodoST>& estados, NodoST& acumulado);
    void actualizar_rec(int pos, int valor, int nodo, int izq, int der,
                        TrazaSegmentTree* traza, vector<EstadoNodoST>& estados);
};

} // namespace logistica
