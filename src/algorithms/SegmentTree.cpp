#include "SegmentTree.hpp"

namespace logistica {

NodoST SegmentTreeDemanda::unir(const NodoST& izq, const NodoST& der) {
    return NodoST{
        izq.suma + der.suma,
        max(izq.maximo, der.maximo)
    };
}

vector<NodoSTSnapshot> SegmentTreeDemanda::exportar_arbol() const {
    vector<NodoSTSnapshot> snap(st.size());
    for (size_t i = 0; i < st.size(); ++i) {
        snap[i] = {st[i].suma, st[i].maximo};
    }
    return snap;
}

void SegmentTreeDemanda::registrar_paso(TrazaSegmentTree* traza,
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
                                        const string& desc) const {
    if (!traza) return;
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
    paso.arbol = exportar_arbol();
    paso.estados_nodos = estados;
    paso.resultado_parcial = {parcial.suma, parcial.maximo};
    paso.nodos_visitados = ultimo_nodos_visitados;
    traza->pasos.push_back(move(paso));
}

void SegmentTreeDemanda::crear_segment_tree(int nodo, int izq, int der) {
    if (izq == der) {
        st[nodo] = NodoST{v[izq], v[izq]}; // Hoja del Segment Tree
        return;
    }
    int medio = (izq + der) / 2;
    crear_segment_tree(nodo * 2, izq, medio);
    crear_segment_tree(nodo * 2 + 1, medio + 1, der);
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

NodoST SegmentTreeDemanda::consulta_rec(int a, int b, int nodo, int izq, int der,
                                        TrazaSegmentTree* traza, vector<EstadoNodoST>& estados,
                                        NodoST& acumulado) {
    ultimo_nodos_visitados++;

    // Caso Base 1: El rango actual no se solapa con [a, b]
    if (der < a || b < izq) {
        if (traza) {
            estados[nodo] = EstadoNodoST::Descartado;
            registrar_paso(traza, estados, false, nodo, izq, der, a, b, -1, acumulado,
                           "Nodo " + to_string(nodo) + " [" + to_string(izq) + "," + to_string(der) + "] descartado",
                           "Fuera del rango consultado [" + to_string(a) + "," + to_string(b) + "]. Se poda y retorna (0, 0).");
        }
        return NodoST{0, 0};
    }

    // Caso Base 2: El rango actual esta completamente contenido en [a, b]
    if (a <= izq && der <= b) {
        acumulado = unir(acumulado, st[nodo]);
        if (traza) {
            estados[nodo] = EstadoNodoST::Incluido;
            registrar_paso(traza, estados, false, nodo, izq, der, a, b, -1, acumulado,
                           "Nodo " + to_string(nodo) + " [" + to_string(izq) + "," + to_string(der) + "] incluido",
                           "Contenido totalmente en [" + to_string(a) + "," + to_string(b) + "]. Aporta suma=" +
                               to_string(st[nodo].suma) + ", max=" + to_string(st[nodo].maximo) + ".");
        }
        return st[nodo];
    }

    // Paso recursivo: solape parcial
    if (traza) {
        estados[nodo] = EstadoNodoST::Parcial;
        registrar_paso(traza, estados, false, nodo, izq, der, a, b, -1, acumulado,
                       "Nodo " + to_string(nodo) + " [" + to_string(izq) + "," + to_string(der) + "] solape parcial",
                       "Se solapa parcialmente con [" + to_string(a) + "," + to_string(b) +
                           "]. Desciende a hijo izq (" + to_string(nodo * 2) + ") y der (" + to_string(nodo * 2 + 1) + ").");
    }

    int medio = (izq + der) / 2;
    NodoST resultado_izq = consulta_rec(a, b, nodo * 2, izq, medio, traza, estados, acumulado);
    NodoST resultado_der = consulta_rec(a, b, nodo * 2 + 1, medio + 1, der, traza, estados, acumulado);
    return unir(resultado_izq, resultado_der);
}

NodoST SegmentTreeDemanda::consulta(int a, int b, TrazaSegmentTree* traza) {
    ultimo_nodos_visitados = 0;
    if (traza) {
        *traza = TrazaSegmentTree{};
        traza->es_actualizacion = false;
    }
    if (N == 0) return NodoST{0, 0};
    if (a > b) swap(a, b);
    a = max(0, a);
    b = min(N - 1, b);
    if (a > b) return NodoST{0, 0};

    vector<EstadoNodoST> estados(st.size(), EstadoNodoST::Inactivo);
    NodoST acumulado{0, 0};

    if (traza) {
        registrar_paso(traza, estados, false, 1, 0, N - 1, a, b, -1, acumulado,
                       "Inicio query(" + to_string(a) + ", " + to_string(b) + ")",
                       "Consultando suma total y pico maximo de demanda en el intervalo [" +
                           to_string(a) + ", " + to_string(b) + "] desde la raiz (nodo 1).");
    }

    NodoST res = consulta_rec(a, b, 1, 0, N - 1, traza, estados, acumulado);

    if (traza) {
        traza->resultado_final = {res.suma, res.maximo};
        registrar_paso(traza, estados, false, 1, 0, N - 1, a, b, -1, res,
                       "Resultado final query(" + to_string(a) + ", " + to_string(b) + ")",
                       "Total acumulado = " + to_string(res.suma) + " pedidos | Pico maximo = " +
                           to_string(res.maximo) + " | Nodos visitados = " + to_string(ultimo_nodos_visitados) + " (O(log N)).");
    }
    return res;
}

void SegmentTreeDemanda::actualizar_rec(int pos, int valor, int nodo, int izq, int der,
                                        TrazaSegmentTree* traza, vector<EstadoNodoST>& estados) {
    ultimo_nodos_visitados++;

    if (izq == der) {
        int anterior = v[izq];
        v[izq] = valor;
        st[nodo] = NodoST{valor, valor};
        if (traza) {
            estados[nodo] = EstadoNodoST::Actualizado;
            registrar_paso(traza, estados, true, nodo, izq, der, pos, pos, pos, st[nodo],
                           "Hoja " + to_string(nodo) + " [franja " + to_string(pos) + "] actualizada",
                           "Valor en franja " + to_string(pos) + " cambia de " + to_string(anterior) +
                               " a " + to_string(valor) + ". Ahora se propagara hacia la raiz.");
        }
        return;
    }

    int medio = (izq + der) / 2;
    if (traza) {
        estados[nodo] = EstadoNodoST::Actualizando;
        string lado = (pos <= medio) ? "izquierdo" : "derecho";
        registrar_paso(traza, estados, true, nodo, izq, der, pos, pos, pos, st[nodo],
                       "Descendiendo por nodo " + to_string(nodo) + " [" + to_string(izq) + "," + to_string(der) + "]",
                       "La franja " + to_string(pos) + " pertenece al hijo " + lado + " (medio=" + to_string(medio) + ").");
    }

    if (pos <= medio) {
        actualizar_rec(pos, valor, nodo * 2, izq, medio, traza, estados);
    } else {
        actualizar_rec(pos, valor, nodo * 2 + 1, medio + 1, der, traza, estados);
    }

    // Recalcular nodo padre al volver de la recursion
    st[nodo] = unir(st[nodo * 2], st[nodo * 2 + 1]);
    if (traza) {
        estados[nodo] = EstadoNodoST::Actualizado;
        registrar_paso(traza, estados, true, nodo, izq, der, pos, pos, pos, st[nodo],
                       "Recalculando padre " + to_string(nodo) + " [" + to_string(izq) + "," + to_string(der) + "]",
                       "Se combinan hijos (" + to_string(nodo * 2) + " y " + to_string(nodo * 2 + 1) +
                           "): suma=" + to_string(st[nodo].suma) + ", max=" + to_string(st[nodo].maximo) + ".");
    }
}

void SegmentTreeDemanda::actualizar(int pos, int delta, TrazaSegmentTree* traza) {
    int nuevo_valor = (pos >= 0 && pos < N) ? max(0, v[pos] + delta) : 0;
    establecer(pos, nuevo_valor, traza);
}

void SegmentTreeDemanda::establecer(int pos, int valor, TrazaSegmentTree* traza) {
    ultimo_nodos_visitados = 0;
    if (traza) {
        *traza = TrazaSegmentTree{};
        traza->es_actualizacion = true;
    }
    if (pos < 0 || pos >= N) return;

    int val_seguro = max(0, valor);
    vector<EstadoNodoST> estados(st.size(), EstadoNodoST::Inactivo);

    if (traza) {
        registrar_paso(traza, estados, true, 1, 0, N - 1, pos, pos, pos, st[1],
                       "Inicio update(franja=" + to_string(pos) + ", nuevo=" + to_string(val_seguro) + ")",
                       "Bajando una sola rama desde la raiz hasta la hoja " + to_string(pos) + " en O(log N).");
    }

    actualizar_rec(pos, val_seguro, 1, 0, N - 1, traza, estados);

    if (traza) {
        traza->resultado_final = {st[1].suma, st[1].maximo};
        registrar_paso(traza, estados, true, 1, 0, N - 1, pos, pos, pos, st[1],
                       "Actualizacion completada",
                       "Arbol actualizado tocando solo " + to_string(ultimo_nodos_visitados) +
                           " nodos (altura O(log N)). Total global=" + to_string(st[1].suma) +
                           ", pico global=" + to_string(st[1].maximo) + ".");
    }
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
