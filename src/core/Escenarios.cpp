#include "Escenarios.hpp"

namespace logistica {

static void construir_mapa_urbano(EscenarioLogistico& esc, bool hora_pico) {
    esc.nodo_almacen = 0;
    esc.nodos = {
        {0,  "Almacen Central",   0.12f, 0.50f, true},
        {1,  "Av. Norte",         0.28f, 0.22f, false},
        {2,  "Plaza Centro",      0.32f, 0.50f, false},
        {3,  "Av. Sur",           0.28f, 0.78f, false},
        {4,  "Zona Miraflores",   0.52f, 0.16f, false},
        {5,  "Rotonda Prado",     0.54f, 0.45f, false},
        {6,  "Mercado Central",   0.52f, 0.74f, false},
        {7,  "Parque Industrial", 0.76f, 0.20f, false},
        {8,  "Sopocachi",         0.74f, 0.52f, false},
        {9,  "Obrajes",           0.76f, 0.82f, false},
        {10, "Zona Este",         0.91f, 0.36f, false},
        {11, "Calacoto",          0.91f, 0.70f, false}
    };

    double t_centro = hora_pico ? 2.2 : 1.2;
    double t_medio  = hora_pico ? 1.6 : 1.1;
    double t_fluido = 1.0;

    // Calles dirigidas con distancia base (min) y factor de tráfico
    esc.aristas = {
        {0, 1,  4.0, t_fluido},
        {0, 2,  3.5, t_centro},
        {0, 3,  4.5, t_fluido},

        {1, 4,  5.0, t_medio},
        {1, 2,  3.0, t_medio},
        {1, 5,  6.0, t_fluido},

        {2, 5,  4.0, t_centro},
        {2, 6,  4.5, t_centro},
        {2, 1,  3.5, t_medio},

        {3, 2,  3.5, t_medio},
        {3, 6,  4.0, t_fluido},

        {4, 7,  5.0, t_fluido},
        {4, 5,  3.5, t_medio},

        {5, 7,  5.5, t_medio},
        {5, 8,  4.0, t_centro},
        {5, 6,  3.5, t_medio},

        {6, 8,  4.5, t_medio},
        {6, 9,  5.0, t_fluido},

        {7, 10, 4.0, t_fluido},
        {7, 8,  4.0, t_medio},

        {8, 10, 4.5, t_medio},
        {8, 11, 5.0, t_centro},
        {8, 9,  3.5, t_fluido},

        {9, 11, 4.0, t_fluido},
        {10, 11, 4.5, t_fluido}
    };
}

EscenarioLogistico crear_escenario_hora_pico() {
    EscenarioLogistico esc;
    esc.nombre = "Turno Manana - Hora Pico";
    esc.descripcion = "16 franjas de 30 min con pico de demanda al mediodia y trafico intenso en el centro.";
    esc.repartidores_k = 4;

    vector<pair<string, int>> demanda = {
        {"08:00", 4},  {"08:30", 6},  {"09:00", 9},  {"09:30", 11},
        {"10:00", 14}, {"10:30", 18}, {"11:00", 24}, {"11:30", 31},
        {"12:00", 38}, {"12:30", 42}, {"13:00", 35}, {"13:30", 26},
        {"14:00", 17}, {"14:30", 13}, {"15:00", 10}, {"15:30", 7}
    };
    for (int i = 0; i < (int)demanda.size(); ++i) {
        esc.franjas.push_back({i, demanda[i].first, demanda[i].second});
    }

    esc.pedidos = {
        {1,  "PED-01", 6,  14, 4,  "Norte"},
        {2,  "PED-02", 7,  22, 7,  "Industrial"},
        {3,  "PED-03", 7,  18, 10, "Este"},
        {4,  "PED-04", 8,  25, 5,  "Centro"},
        {5,  "PED-05", 8,  16, 8,  "Sopocachi"},
        {6,  "PED-06", 8,  30, 11, "Sur-Este"},
        {7,  "PED-07", 9,  12, 2,  "Centro"},
        {8,  "PED-08", 9,  28, 6,  "Mercado"},
        {9,  "PED-09", 9,  20, 9,  "Obrajes"},
        {10, "PED-10", 10, 15, 11, "Calacoto"},
        {11, "PED-11", 10, 24, 10, "Este"},
        {12, "PED-12", 11, 19, 8,  "Sopocachi"}
    };

    construir_mapa_urbano(esc, true);
    return esc;
}

EscenarioLogistico crear_escenario_dia_normal() {
    EscenarioLogistico esc;
    esc.nombre = "Turno Tarde - Demanda Moderada";
    esc.descripcion = "8 franjas de 1 hora ideales para visualizar el Segment Tree completo y trafico fluido.";
    esc.repartidores_k = 3;

    vector<pair<string, int>> demanda = {
        {"13:00", 8},  {"14:00", 12}, {"15:00", 15}, {"16:00", 19},
        {"17:00", 22}, {"18:00", 16}, {"19:00", 11}, {"20:00", 6}
    };
    for (int i = 0; i < (int)demanda.size(); ++i) {
        esc.franjas.push_back({i, demanda[i].first, demanda[i].second});
    }

    esc.pedidos = {
        {1, "PED-01", 1, 15, 4,  "Miraflores"},
        {2, "PED-02", 2, 20, 7,  "Industrial"},
        {3, "PED-03", 3, 10, 5,  "Prado"},
        {4, "PED-04", 3, 25, 8,  "Sopocachi"},
        {5, "PED-05", 4, 18, 10, "Este"},
        {6, "PED-06", 4, 14, 6,  "Mercado"},
        {7, "PED-07", 5, 22, 9,  "Obrajes"},
        {8, "PED-08", 6, 16, 11, "Calacoto"}
    };

    construir_mapa_urbano(esc, false);
    return esc;
}

} // namespace logistica
