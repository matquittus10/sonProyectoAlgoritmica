#include "VistaSegmentTree.hpp"
#include "UiCommon.hpp"

#include "imgui.h"
#include <cmath>
#include <cstdio>

namespace logistica::ui {

namespace {

Color color_estado_st(EstadoNodoST est) {
    switch (est) {
        case EstadoNodoST::Incluido:     return Color{46, 184, 114, 255};  // Verde
        case EstadoNodoST::Parcial:      return Color{234, 179, 8, 255};   // Amarillo
        case EstadoNodoST::Descartado:   return Color{86, 96, 114, 220};   // Gris
        case EstadoNodoST::Actualizando: return Color{56, 189, 248, 255};  // Cyan
        case EstadoNodoST::Actualizado:  return Color{34, 211, 153, 255};  // Verde brillante
        case EstadoNodoST::Visitando:    return Color{129, 140, 248, 255}; // Indigo
        default:                         return Color{34, 42, 58, 255};    // Inactivo
    }
}

Color color_borde_st(EstadoNodoST est, bool es_actual) {
    if (es_actual) return Color{255, 255, 255, 255};
    switch (est) {
        case EstadoNodoST::Incluido:     return Color{110, 231, 183, 255};
        case EstadoNodoST::Parcial:      return Color{253, 224, 71, 255};
        case EstadoNodoST::Descartado:   return Color{120, 132, 152, 220};
        case EstadoNodoST::Actualizando: return Color{125, 211, 252, 255};
        case EstadoNodoST::Actualizado:  return Color{110, 231, 183, 255};
        default:                         return Color{64, 78, 102, 255};
    }
}

int calcular_altura_arbol(int n) {
    if (n <= 1) return 1;
    int h = 1;
    int p = 1;
    while (p < n) {
        p *= 2;
        h++;
    }
    return h + 1;
}

Vector2 pos_nodo_arbol(int izq, int der, int profundidad, int n, int max_niveles, Rectangle area) {
    float fracX = ((izq + der) * 0.5f + 0.5f) / (float)n;
    float x = area.x + fracX * area.width;
    float nivelH = (max_niveles > 1) ? (area.height - 54.0f) / (float)(max_niveles - 1) : 0.0f;
    float y = area.y + 27.0f + profundidad * nivelH;
    return {x, y};
}

void dibujar_aristas_st(int nodo, int izq, int der, int prof, int n, int max_niveles,
                        Rectangle area, const PasoSegmentTree& paso) {
    if (izq == der) return;
    int medio = (izq + der) / 2;
    Vector2 p_padre = pos_nodo_arbol(izq, der, prof, n, max_niveles, area);
    Vector2 p_izq   = pos_nodo_arbol(izq, medio, prof + 1, n, max_niveles, area);
    Vector2 p_der   = pos_nodo_arbol(medio + 1, der, prof + 1, n, max_niveles, area);

    auto color_arista = [&](int hijo) -> Color {
        if (hijo < (int)paso.estados_nodos.size() && paso.estados_nodos[hijo] != EstadoNodoST::Inactivo) {
            Color c = color_estado_st(paso.estados_nodos[hijo]);
            c.a = 210;
            return c;
        }
        return Color{60, 74, 98, 160};
    };

    float grosor_izq = (nodo * 2 < (int)paso.estados_nodos.size() &&
                        paso.estados_nodos[nodo * 2] != EstadoNodoST::Inactivo) ? 2.5f : 1.5f;
    float grosor_der = (nodo * 2 + 1 < (int)paso.estados_nodos.size() &&
                        paso.estados_nodos[nodo * 2 + 1] != EstadoNodoST::Inactivo) ? 2.5f : 1.5f;

    DrawLineEx(p_padre, p_izq, grosor_izq, color_arista(nodo * 2));
    DrawLineEx(p_padre, p_der, grosor_der, color_arista(nodo * 2 + 1));

    dibujar_aristas_st(nodo * 2, izq, medio, prof + 1, n, max_niveles, area, paso);
    dibujar_aristas_st(nodo * 2 + 1, medio + 1, der, prof + 1, n, max_niveles, area, paso);
}

void dibujar_nodos_st(int nodo, int izq, int der, int prof, int n, int max_niveles,
                      Rectangle area, const PasoSegmentTree& paso, float pulso) {
    if (nodo >= (int)paso.arbol.size()) return;

    Vector2 c = pos_nodo_arbol(izq, der, prof, n, max_niveles, area);
    EstadoNodoST est = (nodo < (int)paso.estados_nodos.size())
                           ? paso.estados_nodos[nodo]
                           : EstadoNodoST::Inactivo;
    bool es_actual = (nodo == paso.nodo_actual);

    float slotW = area.width / (float)n;
    float w = (izq == der) ? fminf(68.0f, fmaxf(44.0f, slotW - 5.0f))
                           : fminf(86.0f, fmaxf(58.0f, slotW * 1.45f));
    float h = 42.0f;

    Rectangle box = {c.x - w * 0.5f, c.y - h * 0.5f, w, h};
    Color relleno = color_estado_st(est);
    Color borde = color_borde_st(est, es_actual);

    if (es_actual) {
        float extra = 3.0f + 2.0f * pulso;
        Rectangle halo = {box.x - extra, box.y - extra, box.width + extra * 2.0f, box.height + extra * 2.0f};
        DrawRectangleRoundedLinesEx(halo, 0.28f, 6, 2.0f, Color{255, 255, 255, 190});
    }

    DrawRectangleRounded(box, 0.22f, 6, relleno);
    DrawRectangleRoundedLinesEx(box, 0.22f, 6, es_actual ? 2.4f : 1.3f, borde);

    bool texto_oscuro = (est == EstadoNodoST::Parcial || est == EstadoNodoST::Actualizando ||
                         est == EstadoNodoST::Actualizado);
    Color col_txt = texto_oscuro ? Color{15, 20, 30, 255} : Color{240, 245, 255, 255};
    Color col_sub = texto_oscuro ? Color{30, 40, 55, 255} : Color{185, 200, 220, 255};

    char rango_txt[20];
    if (izq == der) std::snprintf(rango_txt, sizeof(rango_txt), "[%d]", izq);
    else            std::snprintf(rango_txt, sizeof(rango_txt), "[%d,%d]", izq, der);

    char val_txt[32];
    std::snprintf(val_txt, sizeof(val_txt), "S:%d M:%d", paso.arbol[nodo].suma, paso.arbol[nodo].maximo);

    int tw1 = MeasureText(rango_txt, 10);
    int tw2 = MeasureText(val_txt, 10);
    if (tw2 > (int)w - 4) {
        // Dos lineas compactas para hojas angostas (N=16)
        char s_txt[16], m_txt[16];
        std::snprintf(s_txt, sizeof(s_txt), "S:%d", paso.arbol[nodo].suma);
        std::snprintf(m_txt, sizeof(m_txt), "M:%d", paso.arbol[nodo].maximo);
        DrawText(rango_txt, (int)(c.x - tw1 * 0.5f), (int)(box.y + 3), 10, col_sub);
        DrawText(s_txt, (int)(c.x - MeasureText(s_txt, 10) * 0.5f), (int)(box.y + 15), 10, col_txt);
        DrawText(m_txt, (int)(c.x - MeasureText(m_txt, 10) * 0.5f), (int)(box.y + 27), 10, col_txt);
    } else {
        DrawText(rango_txt, (int)(c.x - tw1 * 0.5f), (int)(box.y + 6), 10, col_sub);
        DrawText(val_txt, (int)(c.x - tw2 * 0.5f), (int)(box.y + 21), 10, col_txt);
    }

    if (izq == der) return;
    int medio = (izq + der) / 2;
    dibujar_nodos_st(nodo * 2, izq, medio, prof + 1, n, max_niveles, area, paso, pulso);
    dibujar_nodos_st(nodo * 2 + 1, medio + 1, der, prof + 1, n, max_niveles, area, paso, pulso);
}

} // namespace

void VistaSegmentTree::sincronizar(const SistemaLogistico& sys) {
    query_l = sys.rango_consulta_l;
    query_r = sys.rango_consulta_r;
    int n = (int)sys.escenario.franjas.size();
    franja_sel = (n > 0) ? std::min(franja_sel, n - 1) : 0;
}

bool VistaSegmentTree::dibujar_panel(SistemaLogistico& sys) {
    bool ir_a_mod2 = false;
    int n = (int)sys.escenario.franjas.size();
    if (n <= 0) {
        ImGui::TextDisabled("Sin franjas horarias cargadas.");
        return false;
    }

    query_l = std::max(0, std::min(query_l, n - 1));
    query_r = std::max(0, std::min(query_r, n - 1));
    franja_sel = std::max(0, std::min(franja_sel, n - 1));

    ImGui::TextColored(ImVec4(0.35f, 0.78f, 0.98f, 1.0f), "Modulo 1: Segment Tree");
    ImGui::TextDisabled("Consulta y update en O(log N)");
    ImGui::Separator();

    // --- Seccion Query [L, R] ---
    ImGui::Text("1. Consulta de Rango [L, R]:");
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderInt("##q_l", &query_l, 0, n - 1,
                     ("L = %d (" + sys.escenario.franjas[query_l].etiqueta + ")").c_str());
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderInt("##q_r", &query_r, 0, n - 1,
                     ("R = %d (" + sys.escenario.franjas[query_r].etiqueta + ")").c_str());
    if (query_l > query_r) std::swap(query_l, query_r);

    if (ImGui::Button("Animar query(L, R)", ImVec2(-1.0f, 30.0f))) {
        sys.ejecutar_consulta_demanda(query_l, query_r, true, true);
    }

    ImGui::Spacing();
    ImGui::Separator();

    // --- Seccion Update(franja, delta) ---
    ImGui::Text("2. Actualizar Demanda (update):");
    if (ImGui::BeginCombo("##franja_combo",
                          ("[" + std::to_string(franja_sel) + "] " +
                           sys.escenario.franjas[franja_sel].etiqueta + " (" +
                           std::to_string(sys.escenario.franjas[franja_sel].pedidos) + " ped.)").c_str())) {
        for (int i = 0; i < n; ++i) {
            std::string label = "[" + std::to_string(i) + "] " + sys.escenario.franjas[i].etiqueta +
                                " (" + std::to_string(sys.escenario.franjas[i].pedidos) + ")";
            if (ImGui::Selectable(label.c_str(), franja_sel == i)) {
                franja_sel = i;
            }
        }
        ImGui::EndCombo();
    }

    float avail = ImGui::GetContentRegionAvail().x;
    float bW = (avail - 12.0f) / 4.0f;
    if (ImGui::Button("-5", ImVec2(bW, 26.0f))) sys.ejecutar_actualizacion_demanda(franja_sel, -5, true, true);
    ImGui::SameLine(0, 4.0f);
    if (ImGui::Button("-1", ImVec2(bW, 26.0f))) sys.ejecutar_actualizacion_demanda(franja_sel, -1, true, true);
    ImGui::SameLine(0, 4.0f);
    if (ImGui::Button("+1", ImVec2(bW, 26.0f))) sys.ejecutar_actualizacion_demanda(franja_sel, +1, true, true);
    ImGui::SameLine(0, 4.0f);
    if (ImGui::Button("+5", ImVec2(bW, 26.0f))) sys.ejecutar_actualizacion_demanda(franja_sel, +5, true, true);

    ImGui::SetNextItemWidth(avail * 0.45f);
    ImGui::InputInt("##delta_st", &delta_custom);
    ImGui::SameLine();
    if (ImGui::Button("Aplicar delta", ImVec2(-1.0f, 26.0f))) {
        sys.ejecutar_actualizacion_demanda(franja_sel, delta_custom, true, true);
    }

    ImGui::Spacing();
    ImGui::Separator();

    // --- Resultado operativo ---
    ImGui::Text("Resultado en [%d, %d]:", sys.rango_consulta_l, sys.rango_consulta_r);
    ImGui::BulletText("Total pedidos (sum): %d", sys.ultima_consulta_st.suma);
    ImGui::BulletText("Pico maximo (max): %d", sys.ultima_consulta_st.maximo);
    ImGui::BulletText("Repartidores sugeridos: K = %d", sys.k_sugerido);

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.24f, 0.42f, 0.78f, 1.0f));
    if (ImGui::Button("Usar K sugerido en Modulo 2 ->", ImVec2(-1.0f, 30.0f))) {
        sys.aplicar_k_sugerido();
        sys.ejecutar_balanceo(true, true);
        ir_a_mod2 = true;
    }
    ImGui::PopStyleColor();

    // --- Reproductor paso a paso ---
    std::string titulo = "Sin pasos";
    std::string desc = "Ejecuta query(L, R) o update(franja, delta).";
    if (!sys.traza_st.pasos.empty()) {
        int idx = std::min(sys.player_st.paso_actual, (int)sys.traza_st.pasos.size() - 1);
        titulo = sys.traza_st.pasos[idx].titulo;
        desc = sys.traza_st.pasos[idx].descripcion;
    }
    dibujar_controles_reproductor("st_player", sys.player_st, titulo, desc);

    return ir_a_mod2;
}

void VistaSegmentTree::dibujar_canvas(SistemaLogistico& sys, Rectangle area) {
    DrawRectangleRounded(area, 0.02f, 8, Color{18, 22, 32, 255});
    DrawRectangleRoundedLinesEx(area, 0.02f, 8, 1.5f, Color{52, 66, 90, 255});

    int n = (int)sys.escenario.franjas.size();
    if (n <= 0 || sys.traza_st.pasos.empty()) {
        DrawText("Ejecuta una consulta o actualizacion en el Segment Tree.",
                 (int)area.x + 24, (int)area.y + 24, 18, WHITE);
        return;
    }

    int idx = std::min(sys.player_st.paso_actual, (int)sys.traza_st.pasos.size() - 1);
    const PasoSegmentTree& paso = sys.traza_st.pasos[idx];

    // --- Cabecera y leyenda ---
    DrawText("Modulo 1: Monitoreo de Demanda en Tiempo Real (Segment Tree)",
             (int)area.x + 18, (int)area.y + 12, 18, Color{235, 242, 255, 255});

    float lx = area.x + 18.0f;
    float ly = area.y + 38.0f;
    dibujar_badge(lx, ly, "Incluido", Color{46, 184, 114, 255}, WHITE, 11);
    lx += 74.0f;
    dibujar_badge(lx, ly, "Solape parcial", Color{234, 179, 8, 255}, Color{15, 20, 30, 255}, 11);
    lx += 110.0f;
    dibujar_badge(lx, ly, "Descartado", Color{86, 96, 114, 255}, WHITE, 11);
    lx += 92.0f;
    dibujar_badge(lx, ly, "Actualizando", Color{56, 189, 248, 255}, Color{15, 20, 30, 255}, 11);
    lx += 102.0f;
    dibujar_badge(lx, ly, "Actualizado", Color{34, 211, 153, 255}, Color{15, 20, 30, 255}, 11);

    char metrica[96];
    std::snprintf(metrica, sizeof(metrica), "Parcial -> Sum: %d | Max: %d | Nodos visitados: %d",
                  paso.resultado_parcial.suma, paso.resultado_parcial.maximo, paso.nodos_visitados);
    int mw = MeasureText(metrica, 13);
    DrawText(metrica, (int)(area.x + area.width - mw - 18.0f), (int)(area.y + 15.0f), 13, Color{125, 211, 252, 255});

    // --- ZONA 1: Barras de Demanda por Franja ---
    Rectangle barrasArea = {area.x + 16.0f, area.y + 68.0f, area.width - 32.0f, area.height * 0.24f};
    DrawRectangleRounded(barrasArea, 0.04f, 6, Color{24, 30, 44, 255});
    DrawRectangleRoundedLinesEx(barrasArea, 0.04f, 6, 1.0f, Color{45, 56, 78, 255});

    int max_val = 1;
    for (int val : paso.valores_franjas) {
        if (val > max_val) max_val = val;
    }

    float padX = 16.0f;
    float barSlot = (barrasArea.width - padX * 2.0f) / (float)n;
    float baseY = barrasArea.y + barrasArea.height - 28.0f;
    float maxH = barrasArea.height - 54.0f;

    // Resaltar rango [L, R] consultado en el fondo de las barras
    if (!paso.es_actualizacion && paso.consulta_a >= 0 && paso.consulta_b >= paso.consulta_a) {
        float rx = barrasArea.x + padX + paso.consulta_a * barSlot;
        float rw = (paso.consulta_b - paso.consulta_a + 1) * barSlot;
        DrawRectangleRounded(Rectangle{rx, barrasArea.y + 6.0f, rw, barrasArea.height - 12.0f},
                             0.06f, 4, Color{46, 184, 114, 34});
        DrawRectangleRoundedLinesEx(Rectangle{rx, barrasArea.y + 6.0f, rw, barrasArea.height - 12.0f},
                                    0.06f, 4, 1.4f, Color{46, 184, 114, 160});
    }

    Vector2 mouse = GetMousePosition();
    bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !ImGui::GetIO().WantCaptureMouse;

    for (int i = 0; i < n; ++i) {
        int val = (i < (int)paso.valores_franjas.size()) ? paso.valores_franjas[i] : 0;
        float h = (maxH * val) / (float)max_val;
        float x = barrasArea.x + padX + i * barSlot + 4.0f;
        float w = barSlot - 8.0f;
        float y = baseY - h;

        Rectangle hitRect = {barrasArea.x + padX + i * barSlot, barrasArea.y, barSlot, barrasArea.height};
        if (click && CheckCollisionPointRec(mouse, hitRect)) {
            franja_sel = i;
        }

        bool en_rango = (!paso.es_actualizacion && i >= paso.consulta_a && i <= paso.consulta_b);
        bool es_obj = (paso.es_actualizacion && i == paso.pos_objetivo);

        Color barCol = Color{56, 189, 248, 200};
        if (es_obj) barCol = Color{34, 211, 153, 255};
        else if (en_rango) barCol = Color{72, 199, 142, 235};
        else if (i == franja_sel) barCol = Color{129, 140, 248, 230};

        DrawRectangleRounded(Rectangle{x, y, w, fmaxf(3.0f, h)}, 0.16f, 4, barCol);
        if (i == franja_sel) {
            DrawRectangleRoundedLinesEx(Rectangle{x - 1, y - 1, w + 2, fmaxf(3.0f, h) + 2},
                                        0.16f, 4, 1.6f, WHITE);
        }

        char vtxt[16];
        std::snprintf(vtxt, sizeof(vtxt), "%d", val);
        DrawText(vtxt, (int)(x + w * 0.5f - MeasureText(vtxt, 11) * 0.5f), (int)(y - 14.0f), 11, WHITE);

        char etq[20];
        std::snprintf(etq, sizeof(etq), "%s", sys.escenario.franjas[i].etiqueta.c_str());
        DrawText(etq, (int)(x + w * 0.5f - MeasureText(etq, 10) * 0.5f), (int)(baseY + 4.0f), 10, Color{185, 200, 222, 255});

        char idxt[8];
        std::snprintf(idxt, sizeof(idxt), "[%d]", i);
        DrawText(idxt, (int)(x + w * 0.5f - MeasureText(idxt, 9) * 0.5f), (int)(baseY + 15.0f), 9, Color{120, 138, 165, 255});
    }

    // --- ZONA 2: Arbol Binario del Segment Tree ---
    float pieH = 66.0f;
    float treeTop = barrasArea.y + barrasArea.height + 10.0f;
    Rectangle treeArea = {
        area.x + 16.0f,
        treeTop,
        area.width - 32.0f,
        (area.y + area.height - pieH - 18.0f) - treeTop
    };

    DrawRectangleRounded(treeArea, 0.03f, 6, Color{22, 27, 40, 255});
    DrawRectangleRoundedLinesEx(treeArea, 0.03f, 6, 1.0f, Color{45, 56, 78, 255});

    int max_niveles = calcular_altura_arbol(n);
    float pulso = 0.5f + 0.5f * sinf((float)GetTime() * 6.0f);

    dibujar_aristas_st(1, 0, n - 1, 0, n, max_niveles, treeArea, paso);
    dibujar_nodos_st(1, 0, n - 1, 0, n, max_niveles, treeArea, paso, pulso);

    // --- ZONA 3: Pie de explicacion ---
    Rectangle pieArea = {area.x + 16.0f, area.y + area.height - pieH - 10.0f, area.width - 32.0f, pieH};
    Color acento = paso.es_actualizacion ? Color{56, 189, 248, 255} : Color{72, 199, 142, 255};
    dibujar_pie_explicacion(pieArea, paso.titulo, paso.descripcion,
                            sys.player_st.paso_actual, sys.player_st.total_pasos, acento);
}

} // namespace logistica::ui
