#include "SegmentTree.hpp"

namespace logistica {

NodoST SegmentTreeDemanda::unir(const NodoST& izq, const NodoST& der) {
    return NodoST{
        izq.suma + der.suma,
        max(izq.maximo, der.maximo)
    };
}

void SegmentTreeDemanda::crear_segment_tree(int nodo, int izq, int der) {
    if (izq == der) {
        st[nodo] = NodoST{v[izq], v[izq]}; // Hoja del Segment Tree
        return;
    }
    int medio = (izq + der) / 2;
    // Creamos la izquierda
    crear_segment_tree(nodo * 2, izq, medio);
    // Creamos la derecha
    crear_segment_tree(nodo * 2 + 1, medio + 1, der);
    // Unir resultados de ambos hijos
    st[nodo] = unir(st[nodo * 2], st[nodo * 2 + 1]);
}

void SegmentTreeDemanda::inicializar_segment_tree(const vector<int>& datos) {
    v = datos;
    for (int& x : v) {
        if (x < 0) x = 0;
    }
    N = (int)v.size();
    ultimo_nodos_visitados = 0;
    if (N == 0) {
        st.clear();
        return;
    }
    st.assign(N * 4, NodoST{0, 0});
    crear_segment_tree(1, 0, N - 1);
}

NodoST SegmentTreeDemanda::consulta_rec(int a, int b, int nodo, int izq, int der) {
    ultimo_nodos_visitados++;
    // Caso Base 1: El rango actual no se solapa con [a, b]
    if (der < a || b < izq) return NodoST{0, 0};
    // Caso Base 2: El rango actual esta completamente contenido en [a, b]
    if (a <= izq && der <= b) return st[nodo];
    // Paso recursivo
    int medio = (izq + der) / 2;
    NodoST resultado_izq = consulta_rec(a, b, nodo * 2, izq, medio);
    NodoST resultado_der = consulta_rec(a, b, nodo * 2 + 1, medio + 1, der);
    return unir(resultado_izq, resultado_der);
}

NodoST SegmentTreeDemanda::consulta(int a, int b) {
    ultimo_nodos_visitados = 0;
    if (N == 0) return NodoST{0, 0};
    if (a > b) swap(a, b);
    a = max(0, a);
    b = min(N - 1, b);
    if (a > b) return NodoST{0, 0};
    return consulta_rec(a, b, 1, 0, N - 1);
}

void SegmentTreeDemanda::actualizar_rec(int pos, int valor, int nodo, int izq, int der) {
    ultimo_nodos_visitados++;
    if (izq == der) {
        v[izq] = valor;
        st[nodo] = NodoST{valor, valor};
        return;
    }
    int medio = (izq + der) / 2;
    if (pos <= medio) {
        actualizar_rec(pos, valor, nodo * 2, izq, medio);
    } else {
        actualizar_rec(pos, valor, nodo * 2 + 1, medio + 1, der);
    }
    // Recalcular nodo padre al volver de la recursion
    st[nodo] = unir(st[nodo * 2], st[nodo * 2 + 1]);
}

void SegmentTreeDemanda::actualizar(int pos, int delta) {
    ultimo_nodos_visitados = 0;
    if (pos < 0 || pos >= N) return;
    int nuevo_valor = max(0, v[pos] + delta);
    actualizar_rec(pos, nuevo_valor, 1, 0, N - 1);
}

void SegmentTreeDemanda::establecer(int pos, int valor) {
    ultimo_nodos_visitados = 0;
    if (pos < 0 || pos >= N) return;
    actualizar_rec(pos, max(0, valor), 1, 0, N - 1);
}

int SegmentTreeDemanda::sugerir_repartidores(int a, int b, int capacidad_ref_por_repartidor) {
    if (capacidad_ref_por_repartidor <= 0) capacidad_ref_por_repartidor = 1;
    NodoST res = consulta(a, b);
    if (res.suma == 0) return 1;
    int por_volumen = (res.suma + capacidad_ref_por_repartidor - 1) / capacidad_ref_por_repartidor;
    int refuerzo_pico = (res.maximo >= 35) ? 1 : 0;
    return max(1, por_volumen + refuerzo_pico);
}

} // namespace logistica
