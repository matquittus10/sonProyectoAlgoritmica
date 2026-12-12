#include "VistaBusquedaBinaria.hpp"
#include "UiCommon.hpp"

#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace logistica::ui {

void VistaBusquedaBinaria::sincronizar(const SistemaLogistico& sys) {
    int n_nodos = (int)sys.escenario.nodos.size();
    int n_franjas = (int)sys.escenario.franjas.size();
    int n_ped = (int)sys.escenario.pedidos.size();

    if (n_nodos > 1) nuevo_destino = std::max(1, std::min(nuevo_destino, n_nodos - 1));
    if (n_franjas > 0) nueva_franja = std::max(0, std::min(nueva_franja, n_franjas - 1));
    pedido_edit_idx = (n_ped > 0) ? std::max(0, std::min(pedido_edit_idx, n_ped - 1)) : 0;
}

bool VistaBusquedaBinaria::dibujar_panel(SistemaLogistico& sys) {
    bool ir_a_mod3 = false;

    ImGui::TextColored(ImVec4(0.55f, 0.60f, 1.0f, 1.0f), "Modulo 2: Busqueda Binaria");
    ImGui::TextDisabled("Balanceo contiguo O(M log sum w_i)");
    ImGui::Separator();

    // --- Control de K repartidores ---
    ImGui::Text("1. Repartidores Disponibles (K):");
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::SliderInt("##rep_k", &sys.escenario.repartidores_k, 1, 8, "K = %d repartidores")) {
        sys.ejecutar_balanceo(true, false);
        sys.player_bb.ir_al_final();
    }

    if (ImGui::Button("Animar Busqueda Binaria", ImVec2(-1.0f, 30.0f))) {
        sys.ejecutar_balanceo(true, true);
    }

    ImGui::Spacing();
    ImGui::Separator();

    // --- Gestion interactiva de pedidos ---
    ImGui::Text("2. Definir / Editar Pedidos:");
    int n_nodos = (int)sys.escenario.nodos.size();
    int n_franjas = (int)sys.escenario.franjas.size();
    if (n_nodos > 1) nuevo_destino = std::max(1, std::min(nuevo_destino, n_nodos - 1));
    if (n_franjas > 0) nueva_franja = std::max(0, std::min(nueva_franja, n_franjas - 1));

    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderInt("##nuevo_w", &nuevo_peso, 1, 80, "Peso nuevo pedido: %d");

    if (n_nodos > 1) {
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##nuevo_dest",
                              ("Destino nuevo: [" + std::to_string(nuevo_destino) + "] " +
                               sys.escenario.nodos[nuevo_destino].nombre).c_str())) {
            for (int i = 1; i < n_nodos; ++i) {
                std::string lbl = "[" + std::to_string(i) + "] " + sys.escenario.nodos[i].nombre;
                if (ImGui::Selectable(lbl.c_str(), nuevo_destino == i)) {
                    nuevo_destino = i;
                }
            }
            ImGui::EndCombo();
        }
    }

    if (n_franjas > 0) {
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##nueva_franja",
                              ("Franja: [" + std::to_string(nueva_franja) + "] " +
                               sys.escenario.franjas[nueva_franja].etiqueta).c_str())) {
            for (int i = 0; i < n_franjas; ++i) {
                std::string lbl = "[" + std::to_string(i) + "] " + sys.escenario.franjas[i].etiqueta;
                if (ImGui::Selectable(lbl.c_str(), nueva_franja == i)) {
                    nueva_franja = i;
                }
            }
            ImGui::EndCombo();
        }
    }

    float avail = ImGui::GetContentRegionAvail().x;
    if (ImGui::Button("+ Agregar Pedido", ImVec2(avail * 0.56f, 26.0f))) {
        int next_num = sys.escenario.pedidos.empty() ? 1 : (sys.escenario.pedidos.back().id + 1);
        char cod[24];
        std::snprintf(cod, sizeof(cod), "PED-%02d", next_num);
        std::string zona = (nuevo_destino < n_nodos) ? sys.escenario.nodos[nuevo_destino].nombre : "Urbana";
        sys.agregar_pedido(cod, nueva_franja, nuevo_peso, nuevo_destino, zona);
        pedido_edit_idx = (int)sys.escenario.pedidos.size() - 1;
        sys.ejecutar_balanceo(true, true);
    }
    ImGui::SameLine();
    if (ImGui::Button("Limpiar Lista", ImVec2(-1.0f, 26.0f))) {
        sys.limpiar_pedidos();
        pedido_edit_idx = 0;
        sys.ejecutar_balanceo(true, false);
        sys.player_bb.ir_al_final();
    }

    if (!sys.escenario.pedidos.empty()) {
        int m = (int)sys.escenario.pedidos.size();
        pedido_edit_idx = std::max(0, std::min(pedido_edit_idx, m - 1));
        auto& ped = sys.escenario.pedidos[pedido_edit_idx];

        ImGui::Spacing();
        ImGui::TextDisabled("Editar pedido existente (o clic en el bloque):");

        std::string dest_actual = (ped.nodo_destino >= 0 && ped.nodo_destino < n_nodos)
                                      ? sys.escenario.nodos[ped.nodo_destino].nombre
                                      : "?";
        std::string cur_lbl = ped.codigo + " | w=" + std::to_string(ped.peso) +
                              " -> [" + std::to_string(ped.nodo_destino) + "] " + dest_actual;
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##edit_ped", cur_lbl.c_str())) {
            for (int i = 0; i < m; ++i) {
                const auto& pi = sys.escenario.pedidos[i];
                std::string dname = (pi.nodo_destino >= 0 && pi.nodo_destino < n_nodos)
                                        ? sys.escenario.nodos[pi.nodo_destino].nombre
                                        : "?";
                std::string lbl = pi.codigo + " | w=" + std::to_string(pi.peso) +
                                  " -> [" + std::to_string(pi.nodo_destino) + "] " + dname;
                if (ImGui::Selectable(lbl.c_str(), pedido_edit_idx == i)) {
                    pedido_edit_idx = i;
                }
            }
            ImGui::EndCombo();
        }

        // Editar peso y destino del pedido seleccionado
        auto& ped_sel = sys.escenario.pedidos[pedido_edit_idx];
        ImGui::SetNextItemWidth(avail * 0.52f);
        if (ImGui::SliderInt("##edit_w", &ped_sel.peso, 1, 80, "Peso: %d")) {
            sys.ejecutar_balanceo(true, false);
            sys.player_bb.ir_al_final();
        }
        ImGui::SameLine();
        if (ImGui::Button("Eliminar", ImVec2(-1.0f, 24.0f))) {
            sys.eliminar_pedido(pedido_edit_idx);
            if (pedido_edit_idx >= (int)sys.escenario.pedidos.size() && pedido_edit_idx > 0) {
                pedido_edit_idx--;
            }
            sys.ejecutar_balanceo(true, false);
            sys.player_bb.ir_al_final();
        }

        if (pedido_edit_idx < (int)sys.escenario.pedidos.size() && n_nodos > 1) {
            auto& ps = sys.escenario.pedidos[pedido_edit_idx];
            std::string d_lbl = "Destino: [" + std::to_string(ps.nodo_destino) + "] " +
                                sys.escenario.nodos[ps.nodo_destino].nombre;
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::BeginCombo("##edit_dest", d_lbl.c_str())) {
                for (int i = 1; i < n_nodos; ++i) {
                    std::string lbl = "[" + std::to_string(i) + "] " + sys.escenario.nodos[i].nombre;
                    if (ImGui::Selectable(lbl.c_str(), ps.nodo_destino == i)) {
                        ps.nodo_destino = i;
                        ps.zona = sys.escenario.nodos[i].nombre;
                        sys.ejecutar_balanceo(true, false);
                        sys.player_bb.ir_al_final();
                    }
                }
                ImGui::EndCombo();
            }
        }
    }

    ImGui::Spacing();
    ImGui::Separator();

    // --- Resumen resultado ---
    const auto& bal = sys.ultimo_balanceo;
    ImGui::Text("Resultado Optimo:");
    ImGui::BulletText("Rango inicial: [%d, %d]", bal.low_inicial, bal.high_inicial);
    ImGui::BulletText("Capacidad optima C*: %d", bal.capacidad_optima);
    ImGui::BulletText("Iteraciones binarias: %d", bal.iteraciones);
    ImGui::BulletText("Repartidores usados: %d / %d", bal.repartidores_usados, sys.escenario.repartidores_k);

    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.56f, 0.42f, 1.0f));
    if (ImGui::Button("Despachar Lotes en Modulo 3 ->", ImVec2(-1.0f, 30.0f))) {
        sys.ejecutar_dijkstra(true, true);
        ir_a_mod3 = true;
    }
    ImGui::PopStyleColor();

    // --- Reproductor paso a paso ---
    std::string titulo = "Sin pasos";
    std::string desc = "Presiona 'Animar Busqueda Binaria'.";
    if (!sys.traza_bb.pasos.empty()) {
        int idx = std::min(sys.player_bb.paso_actual, (int)sys.traza_bb.pasos.size() - 1);
        titulo = sys.traza_bb.pasos[idx].titulo;
        desc = sys.traza_bb.pasos[idx].descripcion;
    }
    dibujar_controles_reproductor("bb_player", sys.player_bb, titulo, desc);

    return ir_a_mod3;
}

void VistaBusquedaBinaria::dibujar_canvas(SistemaLogistico& sys, Rectangle area) {
    DrawRectangleRounded(area, 0.02f, 8, Color{18, 22, 32, 255});
    DrawRectangleRoundedLinesEx(area, 0.02f, 8, 1.5f, Color{52, 66, 90, 255});

    if (sys.escenario.pedidos.empty() || sys.traza_bb.pasos.empty()) {
        DrawText("Agrega pedidos y presiona 'Animar Busqueda Binaria'.",
                 (int)area.x + 24, (int)area.y + 24, 18, WHITE);
        return;
    }

    int idx = std::min(sys.player_bb.paso_actual, (int)sys.traza_bb.pasos.size() - 1);
    const PasoBusquedaBinaria& paso = sys.traza_bb.pasos[idx];

    // --- Cabecera ---
    DrawText("Modulo 2: Balanceo de Carga entre Repartidores (Busqueda Binaria en la Respuesta)",
             (int)area.x + 18, (int)area.y + 12, 18, Color{235, 242, 255, 255});

    // Badge de estado en esquina superior derecha
    const char* estado_txt = "EVALUANDO factibilidad(mid)";
    Color estado_col = Color{99, 102, 241, 255};
    if (paso.fase == FaseBB::ResultadoFactible) {
        estado_txt = "FACTIBLE (<= K) -> der = mid";
        estado_col = Color{46, 184, 114, 255};
    } else if (paso.fase == FaseBB::ResultadoInfactible) {
        estado_txt = "INFACTIBLE (> K) -> izq = mid + 1";
        estado_col = Color{239, 83, 80, 255};
    } else if (paso.fase == FaseBB::SolucionFinal) {
        estado_txt = "SOLUCION OPTIMA ENCONTRADA";
        estado_col = Color{245, 158, 11, 255};
    }
    int ew = MeasureText(estado_txt, 13) + 18;
    dibujar_badge(area.x + area.width - ew - 16.0f, area.y + 10.0f, estado_txt, estado_col, WHITE, 13);

    // --- ZONA 1: Espacio de Busqueda [low_inicial, high_inicial] ---
    Rectangle rectaArea = {area.x + 16.0f, area.y + 44.0f, area.width - 32.0f, 94.0f};
    DrawRectangleRounded(rectaArea, 0.06f, 6, Color{24, 30, 44, 255});
    DrawRectangleRoundedLinesEx(rectaArea, 0.06f, 6, 1.0f, Color{45, 56, 78, 255});

    char rInfo[128];
    std::snprintf(rInfo, sizeof(rInfo), "Espacio de Busqueda (Iteracion %d):  izq = %d  |  mid = %d  |  der = %d",
                  paso.iteracion, paso.izq, paso.mid, paso.der);
    DrawText(rInfo, (int)rectaArea.x + 14, (int)rectaArea.y + 10, 14, Color{210, 224, 245, 255});

    int low0 = sys.traza_bb.low_inicial;
    int high0 = std::max(low0 + 1, sys.traza_bb.high_inicial);
    float lineX0 = rectaArea.x + 42.0f;
    float lineX1 = rectaArea.x + rectaArea.width - 42.0f;
    float lineW = lineX1 - lineX0;
    float lineY = rectaArea.y + 56.0f;

    auto val_a_x = [&](int v) -> float {
        float t = (float)(v - low0) / (float)(high0 - low0);
        t = std::max(0.0f, std::min(1.0f, t));
        return lineX0 + t * lineW;
    };

    // Barra base descartada
    DrawRectangleRounded(Rectangle{lineX0, lineY - 5.0f, lineW, 10.0f}, 0.5f, 4, Color{48, 56, 74, 255});

    // Segmento activo [izq, der]
    float xIzq = val_a_x(paso.izq);
    float xDer = val_a_x(paso.der);
    float xMid = val_a_x(paso.mid);
    DrawRectangleRounded(Rectangle{xIzq, lineY - 6.0f, fmaxf(4.0f, xDer - xIzq), 12.0f},
                         0.5f, 4, Color{79, 129, 240, 255});

    // Etiquetas extremos iniciales
    char tLow[24], tHigh[24];
    std::snprintf(tLow, sizeof(tLow), "low:%d", low0);
    std::snprintf(tHigh, sizeof(tHigh), "high:%d", sys.traza_bb.high_inicial);
    DrawText(tLow, (int)lineX0 - 18, (int)lineY + 14, 11, Color{130, 145, 170, 255});
    DrawText(tHigh, (int)lineX1 - MeasureText(tHigh, 11) + 18, (int)lineY + 14, 11, Color{130, 145, 170, 255});

    // Marcadores izq y der
    DrawCircle((int)xIzq, (int)lineY, 6.0f, Color{56, 189, 248, 255});
    DrawCircle((int)xDer, (int)lineY, 6.0f, Color{56, 189, 248, 255});

    // Marcador destacado mid
    Color midCol = (paso.fase == FaseBB::ResultadoInfactible)
                       ? Color{239, 83, 80, 255}
                       : ((paso.fase == FaseBB::ResultadoFactible || paso.fase == FaseBB::SolucionFinal)
                              ? Color{72, 199, 142, 255}
                              : Color{251, 191, 36, 255});
    DrawCircle((int)xMid, (int)lineY, 8.5f, midCol);
    DrawCircleLines((int)xMid, (int)lineY, 10.5f, WHITE);
    char tMid[24];
    std::snprintf(tMid, sizeof(tMid), "mid=%d", paso.mid);
    DrawText(tMid, (int)(xMid - MeasureText(tMid, 12) * 0.5f), (int)(lineY - 26.0f), 12, midCol);

    // --- ZONA 2: Secuencia Contigua de Pedidos (M elementos) ---
    Rectangle pedArea = {area.x + 16.0f, rectaArea.y + rectaArea.height + 10.0f, area.width - 32.0f, 96.0f};
    DrawRectangleRounded(pedArea, 0.06f, 6, Color{24, 30, 44, 255});
    DrawRectangleRoundedLinesEx(pedArea, 0.06f, 6, 1.0f, Color{45, 56, 78, 255});
    DrawText("Secuencia Contigua de Pedidos (clic en cualquier bloque para editar peso/destino):",
             (int)pedArea.x + 14, (int)pedArea.y + 8, 13, Color{190, 204, 224, 255});

    int m = (int)sys.escenario.pedidos.size();
    // Mapear cada pedido al repartidor asignado en el paso actual (-1 si aun no asignado)
    std::vector<int> rep_de_pedido(m, -1);
    for (int r = 0; r < (int)paso.asignacion_parcial.size(); ++r) {
        for (int pidx : paso.asignacion_parcial[r]) {
            if (pidx >= 0 && pidx < m) rep_de_pedido[pidx] = r;
        }
    }

    float padX = 14.0f;
    float pSlot = (pedArea.width - padX * 2.0f) / (float)m;
    float boxY = pedArea.y + 32.0f;
    float boxH = 54.0f;
    Vector2 mouse = GetMousePosition();
    bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !ImGui::GetIO().WantCaptureMouse;

    for (int i = 0; i < m; ++i) {
        float x = pedArea.x + padX + i * pSlot + 3.0f;
        float w = pSlot - 6.0f;
        bool es_actual = (i == paso.pedido_actual);
        bool es_sel = (i == pedido_edit_idx);
        int rep = rep_de_pedido[i];

        Rectangle blk = {x, boxY, w, boxH};
        if (click && CheckCollisionPointRec(mouse, blk)) {
            pedido_edit_idx = i;
        }

        Color relleno = (rep >= 0) ? color_repartidor(rep) : Color{40, 48, 66, 255};
        if (es_actual && paso.fase == FaseBB::ResultadoInfactible) {
            relleno = Color{220, 62, 62, 255};
        }

        DrawRectangleRounded(blk, 0.18f, 4, relleno);
        if (es_actual) {
            DrawRectangleRoundedLinesEx(Rectangle{x - 2, boxY - 2, w + 4, boxH + 4}, 0.18f, 4, 2.2f, WHITE);
            DrawTriangle(Vector2{x + w * 0.5f, boxY - 4.0f},
                         Vector2{x + w * 0.5f + 6.0f, boxY - 12.0f},
                         Vector2{x + w * 0.5f - 6.0f, boxY - 12.0f}, WHITE);
        } else if (es_sel) {
            DrawRectangleRoundedLinesEx(Rectangle{x - 1.5f, boxY - 1.5f, w + 3.0f, boxH + 3.0f},
                                        0.18f, 4, 1.8f, Color{253, 224, 71, 255});
        }

        Color txtCol = (rep >= 0) ? Color{14, 18, 28, 255} : Color{220, 230, 245, 255};
        char wTxt[16], dTxt[16];
        std::snprintf(wTxt, sizeof(wTxt), "w=%d", sys.escenario.pedidos[i].peso);
        std::snprintf(dTxt, sizeof(dTxt), "->N%d", sys.escenario.pedidos[i].nodo_destino);
        const char* cod = sys.escenario.pedidos[i].codigo.c_str();

        if (MeasureText(cod, 10) <= (int)w - 4) {
            DrawText(cod, (int)(x + w * 0.5f - MeasureText(cod, 10) * 0.5f), (int)(boxY + 5), 10, txtCol);
        } else {
            char shortC[8];
            std::snprintf(shortC, sizeof(shortC), "#%d", i + 1);
            DrawText(shortC, (int)(x + w * 0.5f - MeasureText(shortC, 10) * 0.5f), (int)(boxY + 5), 10, txtCol);
        }
        DrawText(wTxt, (int)(x + w * 0.5f - MeasureText(wTxt, 11) * 0.5f), (int)(boxY + 20), 11, txtCol);
        DrawText(dTxt, (int)(x + w * 0.5f - MeasureText(dTxt, 10) * 0.5f), (int)(boxY + 37), 10, txtCol);
    }

    // --- ZONA 3: Contenedores de los K Repartidores ---
    float pieH = 66.0f;
    float carrilesTop = pedArea.y + pedArea.height + 10.0f;
    Rectangle carrilesArea = {
        area.x + 16.0f,
        carrilesTop,
        area.width - 32.0f,
        (area.y + area.height - pieH - 18.0f) - carrilesTop
    };
    DrawRectangleRounded(carrilesArea, 0.04f, 6, Color{22, 27, 40, 255});
    DrawRectangleRoundedLinesEx(carrilesArea, 0.04f, 6, 1.0f, Color{45, 56, 78, 255});

    char subCarril[96];
    std::snprintf(subCarril, sizeof(subCarril),
                  "Simulacion Greedy de factibilidad(C = %d) con K = %d repartidores:",
                  paso.mid, paso.K);
    DrawText(subCarril, (int)carrilesArea.x + 14, (int)carrilesArea.y + 10, 14, Color{215, 226, 244, 255});

    int K = std::max(1, paso.K);
    float leftLabelW = 115.0f;
    float rightInfoW = 105.0f;
    float trackX = carrilesArea.x + leftLabelW;
    float trackW = carrilesArea.width - leftLabelW - rightInfoW - 16.0f;
    float tracksTop = carrilesArea.y + 38.0f;
    float tracksAvailH = carrilesArea.height - 50.0f;
    float rowH = fminf(56.0f, (tracksAvailH - (K - 1) * 8.0f) / (float)K);

    // Escala horizontal: max entre mid y cualquier carga (con 15% de margen visual para ver el limite C=mid)
    int max_escala = std::max(1, paso.mid);
    for (int c : paso.cargas_repartidores) {
        if (c > max_escala) max_escala = c;
    }
    float escala_max_f = (float)max_escala * 1.15f;
    float xLimite = trackX + ((float)paso.mid / escala_max_f) * trackW;

    for (int r = 0; r < K; ++r) {
        float y = tracksTop + r * (rowH + 8.0f);
        bool activo = (r == paso.repartidor_actual &&
                       (paso.fase == FaseBB::EvaluandoPedido || paso.fase == FaseBB::CambioRepartidor));

        char rLbl[24];
        std::snprintf(rLbl, sizeof(rLbl), "Repartidor %d", r + 1);
        DrawText(rLbl, (int)carrilesArea.x + 14, (int)(y + rowH * 0.5f - 7.0f), 13,
                 activo ? WHITE : Color{180, 195, 218, 255});

        // Fondo de pista
        Rectangle pista = {trackX, y, trackW, rowH};
        DrawRectangleRounded(pista, 0.16f, 4, Color{31, 38, 54, 255});
        DrawRectangleRoundedLinesEx(pista, 0.16f, 4, activo ? 1.8f : 1.0f,
                                    activo ? color_repartidor(r) : Color{54, 66, 88, 255});

        // Bloques de pedidos asignados a este repartidor
        float cursorX = trackX + 2.0f;
        Color colRep = color_repartidor(r);
        if (r < (int)paso.asignacion_parcial.size()) {
            for (int pidx : paso.asignacion_parcial[r]) {
                if (pidx < 0 || pidx >= m) continue;
                int w = sys.escenario.pedidos[pidx].peso;
                float bw = ((float)w / escala_max_f) * trackW - 2.0f;
                if (bw < 6.0f) bw = 6.0f;

                Rectangle blk = {cursorX, y + 4.0f, bw, rowH - 8.0f};
                DrawRectangleRounded(blk, 0.18f, 4, colRep);
                DrawRectangleRoundedLinesEx(blk, 0.18f, 4, 1.0f, Color{15, 20, 30, 180});

                char btxt[20];
                std::snprintf(btxt, sizeof(btxt), "#%d (%d)", pidx + 1, w);
                int tw = MeasureText(btxt, 11);
                if (tw <= (int)bw - 6) {
                    DrawText(btxt, (int)(blk.x + bw * 0.5f - tw * 0.5f),
                             (int)(blk.y + blk.height * 0.5f - 5.5f), 11, Color{14, 18, 28, 255});
                }
                cursorX += bw + 2.0f;
            }
        }

        int carga = (r < (int)paso.cargas_repartidores.size()) ? paso.cargas_repartidores[r] : 0;
        char cTxt[32];
        std::snprintf(cTxt, sizeof(cTxt), "%d / %d", carga, paso.mid);
        Color cCol = (carga > paso.mid) ? Color{239, 83, 80, 255} : Color{215, 228, 245, 255};
        DrawText(cTxt, (int)(trackX + trackW + 12.0f), (int)(y + rowH * 0.5f - 7.0f), 13, cCol);
    }

    // Linea vertical limite C = mid atravesando todos los carriles
    float limY0 = tracksTop - 6.0f;
    float limY1 = tracksTop + K * (rowH + 8.0f) - 4.0f;
    for (float dy = limY0; dy < limY1; dy += 10.0f) {
        DrawLineEx(Vector2{xLimite, dy}, Vector2{xLimite, fminf(dy + 5.0f, limY1)}, 2.0f, Color{239, 83, 80, 230});
    }
    char limTxt[24];
    std::snprintf(limTxt, sizeof(limTxt), "Limite C=%d", paso.mid);
    DrawText(limTxt, (int)(xLimite - MeasureText(limTxt, 11) * 0.5f), (int)(limY0 - 15.0f), 11, Color{252, 129, 129, 255});

    // --- ZONA 4: Pie de explicacion ---
    Rectangle pieArea = {area.x + 16.0f, area.y + area.height - pieH - 10.0f, area.width - 32.0f, pieH};
    dibujar_pie_explicacion(pieArea, paso.titulo, paso.descripcion,
                            sys.player_bb.paso_actual, sys.player_bb.total_pasos, estado_col);
}

} // namespace logistica::ui
