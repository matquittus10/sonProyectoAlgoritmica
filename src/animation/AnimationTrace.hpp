#pragma once

#include <bits/stdc++.h>
#include "core/Models.hpp"

namespace logistica {

using namespace std;

// ======================== MODULO 1: SEGMENT TREE ========================

enum class EstadoNodoST {
    Inactivo = 0,
    Visitando,
    Parcial,      // Amarillo: solape parcial, baja a hijos
    Incluido,     // Verde: completamente contenido en [a, b]
    Descartado,   // Gris: fuera de rango [a, b]
    Actualizando, // Cyan: camino hacia la hoja o recomputando padre
    Actualizado   // Verde brillante: nodo actualizado
};

struct NodoSTSnapshot {
    int suma = 0;
    int maximo = 0;
};

struct PasoSegmentTree {
    string titulo;
    string descripcion;
    bool es_actualizacion = false;
    int nodo_actual = -1;
    int rango_izq = 0;
    int rango_der = 0;
    int consulta_a = -1;
    int consulta_b = -1;
    int pos_objetivo = -1;
    vector<int> valores_franjas;
    vector<NodoSTSnapshot> arbol;
    vector<EstadoNodoST> estados_nodos;
    NodoSTSnapshot resultado_parcial;
    int nodos_visitados = 0;
};

struct TrazaSegmentTree {
    bool es_actualizacion = false;
    NodoSTSnapshot resultado_final;
    vector<PasoSegmentTree> pasos;
};

// ======================== MODULO 2: BUSQUEDA BINARIA ========================

enum class FaseBB {
    InicioIteracion = 0,
    EvaluandoPedido,
    CambioRepartidor,
    ResultadoFactible,
    ResultadoInfactible,
    SolucionFinal
};

struct PasoBusquedaBinaria {
    string titulo;
    string descripcion;
    FaseBB fase = FaseBB::InicioIteracion;
    int iteracion = 0;
    int izq = 0;
    int der = 0;
    int mid = 0;
    int K = 1;
    int pedido_actual = -1;
    int repartidor_actual = 0;
    int repartidores_necesarios = 1;
    bool es_factible = false;
    vector<int> cargas_repartidores;
    vector<vector<int>> asignacion_parcial;
};

struct TrazaBusquedaBinaria {
    int low_inicial = 0;
    int high_inicial = 0;
    int capacidad_optima = 0;
    int iteraciones_totales = 0;
    vector<PasoBusquedaBinaria> pasos;
};

// ======================== MODULO 3: DIJKSTRA ========================

enum class FaseDijkstra {
    Inicializar = 0,
    ExtraerMinimo,
    EvaluarArista,
    RelajarArista,
    DescartarArista,
    Finalizado
};

struct PasoDijkstra {
    string titulo;
    string descripcion;
    FaseDijkstra fase = FaseDijkstra::Inicializar;
    int nodo_actual = -1;
    int arista_u = -1;
    int arista_v = -1;
    double peso_arista = 0.0;
    bool relajacion_exitosa = false;
    vector<double> dist;
    vector<int> p;
    vector<bool> visitado;
    vector<pair<double, int>> cola_pq; // Snapshot ordenado del min-heap (set<pair<double,int>>)
    int nodos_procesados = 0;
    int relajaciones = 0;
};

struct TrazaDijkstra {
    int origen = 0;
    vector<PasoDijkstra> pasos;
};

} // namespace logistica
