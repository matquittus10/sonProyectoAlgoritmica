#include "VistaDijkstra.hpp"
#include "UiCommon.hpp"

#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace logistica::ui {

namespace {

bool existe_arista_inversa(const std::vector<AristaMapa>& aristas, int u, int v) {
    for (const auto& a : aristas) {
        if (a.origen == v && a.destino == u) return true;
    }
    return false;
}

void dibujar_flecha_dirigida(Vector2 p1, Vector2 p2, float radio_dest, float grosor, Color col,
                             bool desplazar_lateral) {
    float dx = p2.x - p1.x;
    float dy = p2.y - p1.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1e-3f) return;

    float ux = dx / len;
    float uy = dy / len;
    // Vector perpendicular para separar calles en doble sentido
    float px = -uy;
    float py = ux;
    float offset = desplazar_lateral ? 5.5f : 0.0f;

    Vector2 a = {p1.x + ux * 14.0f + px * offset, p1.y + uy * 14.0f + py * offset};
    Vector2 b = {p2.x - ux * (radio_dest + 4.0f) + px * offset,
                 p2.y - uy * (radio_dest + 4.0f) + py * offset};

    DrawLineEx(a, b, grosor, col);

    // Punta de flecha
    float arrowLen = 8.5f + grosor * 0.6f;
    float arrowHalfW = 4.2f + grosor * 0.35f;
    Vector2 base = {b.x - ux * arrowLen, b.y - uy * arrowLen};
    Vector2 izq  = {base.x + px * arrowHalfW, base.y + py * arrowHalfW};
    Vector2 der  = {base.x - px * arrowHalfW, base.y - py * arrowHalfW};
    DrawTriangle(b, der, izq, col);
}

Vector2 punto_medio_arista(Vector2 p1, Vector2 p2, bool desplazar_lateral) {
    float dx = p2.x - p1.x;
    float dy = p2.y - p1.y;
    float len = std::sqrt(dx * dx + dy * dy);
    float px = (len > 1e-3f) ? (-dy / len) : 0.0f;
    float py = (len > 1e-3f) ? (dx / len) : 0.0f;
    float offset = desplazar_lateral ? 12.0f : 0.0f;
    return {(p1.x + p2.x) * 0.5f + px * offset, (p1.y + p2.y) * 0.5f + py * offset};
}

Color color_trafico(double factor, unsigned char alpha = 210) {
    if (factor >= 2.0) return Color{239, 83, 80, alpha};  // Congestionado
    if (factor >= 1.4) return Color{251, 191, 36, alpha}; // Moderado
    return Color{72, 199, 142, alpha};                    // Fluido
}

void dibujar_ruta_animada(const RutaOptima& ruta, const std::vector<NodoMapa>& nodos,
                          Rectangle grafo, Color col, float grosor, float fase_anim) {
    if (!ruta.alcanzable || ruta.camino.size() < 2) return;

    std::vector<Vector2> pts;
    pts.reserve(ruta.camino.size());
    for (int id : ruta.camino) {
        pts.push_back({grafo.x + nodos[id].x * grafo.width, grafo.y + nodos[id].y * grafo.height});
    }

    float total_len = 0.0f;
    std::vector<float> seg_lens;
    for (size_t i = 0; i + 1 < pts.size(); ++i) {
        float dx = pts[i + 1].x - pts[i].x;
        float dy = pts[i + 1].y - pts[i].y;
        float l = std::sqrt(dx * dx + dy * dy);
        seg_lens.push_back(l);
        total_len += l;

        DrawLineEx(pts[i], pts[i + 1], grosor + 4.0f, Color{col.r, col.g, col.b, 60});
        dibujar_flecha_dirigida(pts[i], pts[i + 1], 14.0f, grosor, col, false);
    }

    // Particula animada desplazandose desde el almacen hasta el destino
    if (total_len > 1.0f) {
        float dist_obj = std::fmod(fase_anim, 1.0f) * total_len;
        float acum = 0.0f;
        for (size_t i = 0; i < seg_lens.size(); ++i) {
            if (acum + seg_lens[i] >= dist_obj || i + 1 == seg_lens.size()) {
                float t = (seg_lens[i] > 1e-3f) ? (dist_obj - acum) / seg_lens[i] : 0.0f;
                t = std::max(0.0f, std::min(1.0f, t));
                Vector2 dot = {
                    pts[i].x + (pts[i + 1].x - pts[i].x) * t,
                    pts[i].y + (pts[i + 1].y - pts[i].y) * t
                };
                DrawCircleV(dot, 6.0f, WHITE);
                DrawCircleV(dot, 4.0f, col);
                break;
            }
            acum += seg_lens[i];
        }
    }
}

} // namespace

void VistaDijkstra::sincronizar(const SistemaLogistico& sys) {
    int n_aristas = (int)sys.escenario.aristas.size();
    int n_nodos = (int)sys.escenario.nodos.size();
    int n_desp = (int)sys.resumen_despacho.despachos.size();

    arista_sel = (n_aristas > 0) ? std::max(0, std::min(arista_sel, n_aristas - 1)) : 0;
    destino_sel = (n_nodos > 1) ? std::max(1, std::min(destino_sel, n_nodos - 1)) : 0;
    repartidor_sel = (n_desp > 0) ? std::max(0, std::min(repartidor_sel, n_desp - 1)) : 0;
}

void VistaDijkstra::dibujar_panel(SistemaLogistico& sys) {
    int n_nodos = (int)sys.escenario.nodos.size();
    int n_aristas = (int)sys.escenario.aristas.size();
    if (n_nodos == 0) {
        ImGui::TextDisabled("Sin mapa cargado.");
        return;
    }

    destino_sel = (n_nodos > 1) ? std::max(1, std::min(destino_sel, n_nodos - 1)) : 0;
    arista_sel = (n_aristas > 0) ? std::max(0, std::min(arista_sel, n_aristas - 1)) : 0;

    ImGui::TextColored(ImVec4(0.30f, 0.85f, 0.58f, 1.0f), "Modulo 3: Dijkstra");
    ImGui::TextDisabled("Rutas optimas O((V + E) log V)");
    ImGui::Separator();

    if (ImGui::Button("Animar DIJKSTRA(Almacen)", ImVec2(-1.0f, 30.0f))) {
        sys.ejecutar_dijkstra(true, true);
    }

    ImGui::Spacing();
    ImGui::Separator();

    // --- 1. Modo de visualizacion de ruta ---
    ImGui::Text("1. Ruta a Resaltar al Finalizar:");
    ImGui::RadioButton("Destino", &modo_ruta, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Por Repartidor", &modo_ruta, 1);

    if (modo_ruta == 0 && n_nodos > 1) {
        ImGui::SetNextItemWidth(-1.0f);
        std::string cur = "[" + std::to_string(destino_sel) + "] " + sys.escenario.nodos[destino_sel].nombre;
        if (ImGui::BeginCombo("##dest_sel", cur.c_str())) {
            for (int i = 1; i < n_nodos; ++i) {
                std::string lbl = "[" + std::to_string(i) + "] " + sys.escenario.nodos[i].nombre;
                if (ImGui::Selectable(lbl.c_str(), destino_sel == i)) {
                    destino_sel = i;
                }
            }
            ImGui::EndCombo();
        }
        RutaOptima r = sys.router.reconstruir_camino(destino_sel);
        if (r.alcanzable) {
            ImGui::BulletText("Tiempo minimo: %.1f min", r.tiempo_total);
            std::string sec;
            for (size_t i = 0; i < r.camino.size(); ++i) {
                if (i > 0) sec += " -> ";
                sec += std::to_string(r.camino[i]);
            }
            ImGui::TextWrapped("Camino: %s", sec.c_str());
        } else {
            ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.35f, 1.0f), "Destino inalcanzable");
        }
    } else if (!sys.resumen_despacho.despachos.empty()) {
        int nd = (int)sys.resumen_despacho.despachos.size();
        repartidor_sel = std::max(0, std::min(repartidor_sel, nd - 1));
        const auto& desp = sys.resumen_despacho.despachos[repartidor_sel];

        ImGui::SetNextItemWidth(-1.0f);
        std::string rLbl = "Repartidor " + std::to_string(desp.repartidor_id) +
                           " (" + std::to_string(desp.rutas_destinos.size()) + " dest.)";
        if (ImGui::BeginCombo("##rep_ruta_sel", rLbl.c_str())) {
            for (int i = 0; i < nd; ++i) {
                const auto& d = sys.resumen_despacho.despachos[i];
                std::string lbl = "Repartidor " + std::to_string(d.repartidor_id) +
                                  " (" + std::to_string(d.indices_pedidos.size()) + " ped.)";
                if (ImGui::Selectable(lbl.c_str(), repartidor_sel == i)) {
                    repartidor_sel = i;
                }
            }
            ImGui::EndCombo();
        }
        ImGui::BulletText("Carga lote: %d | Destinos: %d", desp.carga_total, (int)desp.rutas_destinos.size());
        ImGui::BulletText("Suma rutas: %.1f min", desp.tiempo_estimado_total);

        // Lista detallada de cada destino y su ruta optima para este repartidor
        ImGui::BeginChild("##dest_rep_list", ImVec2(-1.0f, 104.0f), ImGuiChildFlags_Borders);
        if (desp.rutas_destinos.empty()) {
            ImGui::TextDisabled("Sin destinos asignados.");
        } else {
            for (const auto& ruta : desp.rutas_destinos) {
                std::string nom = (ruta.destino >= 0 && ruta.destino < n_nodos)
                                      ? sys.escenario.nodos[ruta.destino].nombre
                                      : "?";
                if (ruta.alcanzable) {
                    ImGui::TextColored(ImVec4(0.45f, 0.88f, 0.98f, 1.0f), "[%d] %s (%.1fm)",
                                       ruta.destino, nom.c_str(), ruta.tiempo_total);
                    std::string sec;
                    for (size_t k = 0; k < ruta.camino.size(); ++k) {
                        if (k > 0) sec += "->";
                        sec += std::to_string(ruta.camino[k]);
                    }
                    ImGui::TextDisabled("  Ruta: %s", sec.c_str());
                } else {
                    ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.35f, 1.0f), "[%d] %s (inalcanzable)",
                                       ruta.destino, nom.c_str());
                }
            }
        }
        ImGui::EndChild();
    }

    ImGui::Spacing();
    ImGui::Separator();

    // --- Lista de pedidos del turno (clic para resaltar su destino en el mapa) ---
    ImGui::Text("2. Pedidos del Turno (%d):", (int)sys.escenario.pedidos.size());
    ImGui::BeginChild("##ped_dijk_list", ImVec2(-1.0f, 112.0f), ImGuiChildFlags_Borders);
    if (sys.escenario.pedidos.empty()) {
        ImGui::TextDisabled("No hay pedidos cargados.");
    } else {
        // Mapa pedido -> repartidor
        std::vector<int> rep_de_ped(sys.escenario.pedidos.size(), -1);
        for (const auto& d : sys.resumen_despacho.despachos) {
            for (int pidx : d.indices_pedidos) {
                if (pidx >= 0 && pidx < (int)rep_de_ped.size()) {
                    rep_de_ped[pidx] = d.repartidor_id;
                }
            }
        }

        for (int i = 0; i < (int)sys.escenario.pedidos.size(); ++i) {
            const auto& p = sys.escenario.pedidos[i];
            std::string dnom = (p.nodo_destino >= 0 && p.nodo_destino < n_nodos)
                                   ? sys.escenario.nodos[p.nodo_destino].nombre
                                   : "?";
            RutaOptima rp = sys.router.reconstruir_camino(p.nodo_destino);
            char row[140];
            if (rp.alcanzable) {
                std::snprintf(row, sizeof(row), "%s (w=%d, R%d) -> [%d] %s (%.1fm)",
                              p.codigo.c_str(), p.peso, rep_de_ped[i],
                              p.nodo_destino, dnom.c_str(), rp.tiempo_total);
            } else {
                std::snprintf(row, sizeof(row), "%s (w=%d, R%d) -> [%d] %s (INF)",
                              p.codigo.c_str(), p.peso, rep_de_ped[i],
                              p.nodo_destino, dnom.c_str());
            }
            bool sel = (modo_ruta == 0 && destino_sel == p.nodo_destino);
            if (ImGui::Selectable(row, sel)) {
                destino_sel = p.nodo_destino;
                modo_ruta = 0;
            }
        }
    }
    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::Separator();

    // --- 3. Editor de trafico en vivo ---
    ImGui::Text("3. Trafico en Vivo (t = d * factor):");
    if (n_aristas > 0) {
        auto& ar = sys.escenario.aristas[arista_sel];
        char arLbl[96];
        std::snprintf(arLbl, sizeof(arLbl), "%d -> %d (%.1f x %.1f = %.1fm)",
                      ar.origen, ar.destino, ar.distancia, ar.factor_trafico, ar.peso_efectivo());

        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##arista_sel", arLbl)) {
            for (int i = 0; i < n_aristas; ++i) {
                const auto& e = sys.escenario.aristas[i];
                char it[96];
                std::snprintf(it, sizeof(it), "%d -> %d | d=%.1f | f=%.1fx (%.1fm)",
                              e.origen, e.destino, e.distancia, e.factor_trafico, e.peso_efectivo());
                if (ImGui::Selectable(it, arista_sel == i)) {
                    arista_sel = i;
                }
            }
            ImGui::EndCombo();
        }

        float factor_f = (float)ar.factor_trafico;
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::SliderFloat("##traf_slider", &factor_f, 1.0f, 3.0f, "Factor trafico: %.1fx")) {
            sys.ajustar_trafico_arista(arista_sel, (double)factor_f);
            sys.ejecutar_dijkstra(true, false);
            sys.player_dijkstra.ir_al_final();
        }

        float avail = ImGui::GetContentRegionAvail().x;
        float bW = (avail - 8.0f) / 3.0f;
        if (ImGui::Button("Fluido", ImVec2(bW, 24.0f))) {
            sys.ajustar_trafico_arista(arista_sel, 1.0);
            sys.ejecutar_dijkstra(true, true);
        }
        ImGui::SameLine(0, 4.0f);
        if (ImGui::Button("Medio", ImVec2(bW, 24.0f))) {
            sys.ajustar_trafico_arista(arista_sel, 1.6);
            sys.ejecutar_dijkstra(true, true);
        }
        ImGui::SameLine(0, 4.0f);
        if (ImGui::Button("Pico", ImVec2(bW, 24.0f))) {
            sys.ajustar_trafico_arista(arista_sel, 2.5);
            sys.ejecutar_dijkstra(true, true);
        }

        float b2 = (avail - 4.0f) * 0.5f;
        if (ImGui::Button("Despejar Todo", ImVec2(b2, 24.0f))) {
            for (int i = 0; i < n_aristas; ++i) sys.ajustar_trafico_arista(i, 1.0);
            sys.ejecutar_dijkstra(true, true);
        }
        ImGui::SameLine(0, 4.0f);
        if (ImGui::Button("Trafico Centro", ImVec2(b2, 24.0f))) {
            for (int i = 0; i < n_aristas; ++i) {
                auto& e = sys.escenario.aristas[i];
                bool es_centro = (e.origen == 2 || e.destino == 2 || e.origen == 5 || e.destino == 5);
                sys.ajustar_trafico_arista(i, es_centro ? 2.6 : 1.0);
            }
            sys.ejecutar_dijkstra(true, true);
        }
    }

    // --- 3. Reproductor paso a paso ---
    std::string titulo = "Sin pasos";
    std::string desc = "Presiona 'Animar DIJKSTRA(Almacen)'.";
    if (!sys.traza_dijkstra.pasos.empty()) {
        int idx = std::min(sys.player_dijkstra.paso_actual, (int)sys.traza_dijkstra.pasos.size() - 1);
        titulo = sys.traza_dijkstra.pasos[idx].titulo;
        desc = sys.traza_dijkstra.pasos[idx].descripcion;
    }
    dibujar_controles_reproductor("dijk_player", sys.player_dijkstra, titulo, desc);
}

void VistaDijkstra::dibujar_canvas(SistemaLogistico& sys, Rectangle area) {
    DrawRectangleRounded(area, 0.02f, 8, Color{18, 22, 32, 255});
    DrawRectangleRoundedLinesEx(area, 0.02f, 8, 1.5f, Color{52, 66, 90, 255});

    int V = (int)sys.escenario.nodos.size();
    if (V == 0 || sys.traza_dijkstra.pasos.empty()) {
        DrawText("Presiona 'Animar DIJKSTRA(Almacen)' para ver el algoritmo.",
                 (int)area.x + 24, (int)area.y + 24, 18, WHITE);
        return;
    }

    int idx = std::min(sys.player_dijkstra.paso_actual, (int)sys.traza_dijkstra.pasos.size() - 1);
    const PasoDijkstra& paso = sys.traza_dijkstra.pasos[idx];

    // --- Cabecera y leyenda ---
    DrawText("Modulo 3: Calculo de Rutas Optimas con Trafico (Grafo Dirigido - Dijkstra)",
             (int)area.x + 18, (int)area.y + 12, 18, Color{235, 242, 255, 255});

    float lx = area.x + 18.0f;
    float ly = area.y + 38.0f;
    dibujar_badge(lx, ly, "Fluido", Color{72, 199, 142, 255}, Color{12, 16, 24, 255}, 11);
    lx += 62.0f;
    dibujar_badge(lx, ly, "Moderado", Color{251, 191, 36, 255}, Color{12, 16, 24, 255}, 11);
    lx += 82.0f;
    dibujar_badge(lx, ly, "Congestionado", Color{239, 83, 80, 255}, WHITE, 11);
    lx += 112.0f;
    dibujar_badge(lx, ly, "Relajacion OK", Color{56, 189, 248, 255}, Color{12, 16, 24, 255}, 11);
    lx += 108.0f;
    dibujar_badge(lx, ly, "Visitado", Color{46, 184, 114, 255}, WHITE, 11);

    char stats[96];
    std::snprintf(stats, sizeof(stats), "Procesados: %d/%d | Relajaciones: %d | |pq|=%d",
                  paso.nodos_procesados, V, paso.relajaciones, (int)paso.cola_pq.size());
    int sw = MeasureText(stats, 13);
    DrawText(stats, (int)(area.x + area.width - sw - 18.0f), (int)(area.y + 14.0f), 13, Color{125, 211, 252, 255});

    // --- Layout dividido: Mapa (izquierda) + Estructuras pq/dist/p (derecha) ---
    float pieH = 66.0f;
    float contentTop = area.y + 66.0f;
    float contentH = (area.y + area.height - pieH - 18.0f) - contentTop;
    float rightW = fminf(275.0f, area.width * 0.29f);

    Rectangle mapPanel = {area.x + 16.0f, contentTop, area.width - rightW - 42.0f, contentH};
    Rectangle dataPanel = {mapPanel.x + mapPanel.width + 10.0f, contentTop, rightW, contentH};

    // ==================== PANEL IZQUIERDO: MAPA URBANO ====================
    DrawRectangleRounded(mapPanel, 0.03f, 6, Color{22, 27, 40, 255});
    DrawRectangleRoundedLinesEx(mapPanel, 0.03f, 6, 1.0f, Color{45, 56, 78, 255});

    // Cuadricula sutil tipo mapa
    for (float gx = mapPanel.x + 40.0f; gx < mapPanel.x + mapPanel.width; gx += 48.0f) {
        DrawLine((int)gx, (int)mapPanel.y + 4, (int)gx, (int)(mapPanel.y + mapPanel.height - 4), Color{32, 40, 58, 120});
    }
    for (float gy = mapPanel.y + 40.0f; gy < mapPanel.y + mapPanel.height; gy += 48.0f) {
        DrawLine((int)mapPanel.x + 4, (int)gy, (int)(mapPanel.x + mapPanel.width - 4), (int)gy, Color{32, 40, 58, 120});
    }

    Rectangle grafo = {mapPanel.x + 36.0f, mapPanel.y + 34.0f, mapPanel.width - 72.0f, mapPanel.height - 76.0f};
    auto pos_nodo = [&](int id) -> Vector2 {
        return {grafo.x + sys.escenario.nodos[id].x * grafo.width,
                grafo.y + sys.escenario.nodos[id].y * grafo.height};
    };

    // 1) Dibujar todas las calles dirigidas
    for (int i = 0; i < (int)sys.escenario.aristas.size(); ++i) {
        const auto& e = sys.escenario.aristas[i];
        Vector2 p1 = pos_nodo(e.origen);
        Vector2 p2 = pos_nodo(e.destino);
        bool bidir = existe_arista_inversa(sys.escenario.aristas, e.origen, e.destino);

        bool es_arista_paso = (e.origen == paso.arista_u && e.destino == paso.arista_v);
        bool en_spt = (e.destino < (int)paso.p.size() && paso.p[e.destino] == e.origen);

        Color col = color_trafico(e.factor_trafico, 155);
        float grosor = 2.0f;

        if (en_spt) {
            col = Color{129, 140, 248, 225};
            grosor = 2.8f;
        }
        if (i == arista_sel) {
            grosor = 3.2f;
        }
        if (es_arista_paso) {
            col = paso.relajacion_exitosa ? Color{56, 189, 248, 255} : Color{251, 146, 60, 255};
            grosor = 4.4f;
        }

        float rDest = sys.escenario.nodos[e.destino].es_almacen ? 18.0f : 14.0f;
        dibujar_flecha_dirigida(p1, p2, rDest, grosor, col, bidir);

        // Etiqueta con peso efectivo t = d * f
        Vector2 mid = punto_medio_arista(p1, p2, bidir);
        char wTxt[16];
        std::snprintf(wTxt, sizeof(wTxt), "%.1f", e.peso_efectivo());
        int tw = MeasureText(wTxt, 10);
        Rectangle pill = {mid.x - tw * 0.5f - 4.0f, mid.y - 7.0f, (float)tw + 8.0f, 14.0f};
        DrawRectangleRounded(pill, 0.4f, 4, es_arista_paso ? col : Color{16, 20, 30, 225});
        Color txtCol = es_arista_paso ? Color{12, 16, 24, 255} : color_trafico(e.factor_trafico, 255);
        DrawText(wTxt, (int)(mid.x - tw * 0.5f), (int)(mid.y - 5.0f), 10, txtCol);
    }

    // 2) Al finalizar Dijkstra, resaltar ruta optima reconstruida con particula en movimiento
    if (paso.fase == FaseDijkstra::Finalizado) {
        float fase = (float)GetTime() * 0.45f;
        if (modo_ruta == 0) {
            RutaOptima r = sys.router.reconstruir_camino(destino_sel);
            dibujar_ruta_animada(r, sys.escenario.nodos, grafo, Color{56, 189, 248, 255}, 4.2f, fase);
        } else if (!sys.resumen_despacho.despachos.empty()) {
            int nd = (int)sys.resumen_despacho.despachos.size();
            repartidor_sel = std::max(0, std::min(repartidor_sel, nd - 1));
            const auto& desp = sys.resumen_despacho.despachos[repartidor_sel];
            Color colRep = color_repartidor(repartidor_sel);
            for (size_t k = 0; k < desp.rutas_destinos.size(); ++k) {
                dibujar_ruta_animada(desp.rutas_destinos[k], sys.escenario.nodos, grafo,
                                     colRep, 3.8f, fase + (float)k * 0.23f);
            }
        }
    }

    // 3) Determinar nodos en cola_pq para colorear el mapa
    std::vector<bool> en_pq(V, false);
    for (const auto& kv : paso.cola_pq) {
        if (kv.second >= 0 && kv.second < V) en_pq[kv.second] = true;
    }

    // 4) Dibujar nodos e interaccion por clic para seleccionar destino
    Vector2 mouse = GetMousePosition();
    bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !ImGui::GetIO().WantCaptureMouse;
    float pulso = 0.5f + 0.5f * sinf((float)GetTime() * 6.0f);

    for (int i = 0; i < V; ++i) {
        const auto& n = sys.escenario.nodos[i];
        Vector2 pos = pos_nodo(i);
        float radio = n.es_almacen ? 18.0f : 14.0f;

        if (click && i != sys.escenario.nodo_almacen && CheckCollisionPointCircle(mouse, pos, radio + 6.0f)) {
            destino_sel = i;
            modo_ruta = 0;
        }

        bool es_actual = (i == paso.nodo_actual);
        bool es_visitado = (i < (int)paso.visitado.size() && paso.visitado[i]);
        bool es_relajado = (i == paso.arista_v && paso.relajacion_exitosa);

        Color relleno = Color{52, 62, 82, 255};
        if (n.es_almacen) relleno = Color{14, 165, 233, 255};
        else if (es_visitado) relleno = Color{46, 184, 114, 255};
        else if (en_pq[i]) relleno = Color{99, 102, 241, 255};

        if (es_relajado) relleno = Color{56, 189, 248, 255};

        if (es_actual) {
            DrawCircleLines((int)pos.x, (int)pos.y, radio + 4.0f + 2.5f * pulso, Color{251, 191, 36, 255});
            DrawCircleLines((int)pos.x, (int)pos.y, radio + 6.5f + 2.5f * pulso, WHITE);
        } else if (modo_ruta == 0 && i == destino_sel) {
            DrawCircleLines((int)pos.x, (int)pos.y, radio + 4.5f, Color{56, 189, 248, 255});
        }

        DrawCircleV(pos, radio + 2.0f, Color{14, 18, 28, 255});
        DrawCircleV(pos, radio, relleno);

        char idTxt[8];
        std::snprintf(idTxt, sizeof(idTxt), "%d", n.id);
        int idw = MeasureText(idTxt, 13);
        DrawText(idTxt, (int)(pos.x - idw * 0.5f), (int)(pos.y - 6.5f), 13, WHITE);

        // Nombre del nodo debajo
        int nw = MeasureText(n.nombre.c_str(), 10);
        DrawText(n.nombre.c_str(), (int)(pos.x - nw * 0.5f), (int)(pos.y + radio + 3.0f), 10, Color{205, 218, 236, 255});

        // Distancia actual dist[i] arriba del nodo
        char dTxt[20];
        if (i < (int)paso.dist.size() && paso.dist[i] < INF_DIST * 0.5) {
            std::snprintf(dTxt, sizeof(dTxt), "%.1fm", paso.dist[i]);
        } else {
            std::snprintf(dTxt, sizeof(dTxt), "INF");
        }
        int dw = MeasureText(dTxt, 10);
        Color dCol = (i < (int)paso.dist.size() && paso.dist[i] < INF_DIST * 0.5)
                         ? Color{253, 224, 71, 255}
                         : Color{130, 145, 168, 255};
        DrawText(dTxt, (int)(pos.x - dw * 0.5f), (int)(pos.y - radio - 14.0f), 10, dCol);
    }

    DrawText("Tip: haz clic en cualquier nodo del mapa para inspeccionar su ruta optima",
             (int)mapPanel.x + 12, (int)(mapPanel.y + mapPanel.height - 18.0f), 11, Color{138, 154, 180, 255});

    // ==================== PANEL DERECHO: pq + tabla dist[] / p[] ====================
    float pqH = fmaxf(130.0f, dataPanel.height * 0.34f);
    Rectangle pqBox = {dataPanel.x, dataPanel.y, dataPanel.width, pqH};
    Rectangle tblBox = {dataPanel.x, dataPanel.y + pqH + 10.0f, dataPanel.width, dataPanel.height - pqH - 10.0f};

    // Caja Cola de Prioridad (pq)
    DrawRectangleRounded(pqBox, 0.04f, 6, Color{24, 30, 44, 255});
    DrawRectangleRoundedLinesEx(pqBox, 0.04f, 6, 1.0f, Color{64, 80, 110, 255});
    DrawText("Cola de Prioridad (set pq):", (int)pqBox.x + 10, (int)pqBox.y + 8, 13, Color{125, 211, 252, 255});

    if (paso.cola_pq.empty()) {
        DrawText("(vacia)", (int)pqBox.x + 14, (int)pqBox.y + 34, 13, Color{140, 155, 180, 255});
    } else {
        float y = pqBox.y + 30.0f;
        int maxItems = (int)((pqBox.height - 36.0f) / 22.0f);
        for (int k = 0; k < (int)paso.cola_pq.size() && k < maxItems; ++k) {
            const auto& item = paso.cola_pq[k];
            Rectangle row = {pqBox.x + 8.0f, y, pqBox.width - 16.0f, 19.0f};
            Color bg = (k == 0) ? Color{46, 184, 114, 90} : Color{36, 44, 62, 255};
            DrawRectangleRounded(row, 0.25f, 4, bg);

            char entry[64];
            std::snprintf(entry, sizeof(entry), "%s(%.1fm, nodo %d)",
                          (k == 0 ? "MIN -> " : "       "), item.first, item.second);
            DrawText(entry, (int)row.x + 6, (int)row.y + 3, 11, (k == 0) ? Color{167, 243, 208, 255} : WHITE);
            y += 22.0f;
        }
    }

    // Caja Tabla dist[] y p[]
    DrawRectangleRounded(tblBox, 0.04f, 6, Color{24, 30, 44, 255});
    DrawRectangleRoundedLinesEx(tblBox, 0.04f, 6, 1.0f, Color{64, 80, 110, 255});
    DrawText("Tabla en Vivo: dist[] y p[]", (int)tblBox.x + 10, (int)tblBox.y + 8, 13, Color{253, 224, 71, 255});

    float ty = tblBox.y + 28.0f;
    DrawText("Nodo", (int)tblBox.x + 10, (int)ty, 11, Color{160, 175, 200, 255});
    DrawText("dist[]", (int)tblBox.x + 125, (int)ty, 11, Color{160, 175, 200, 255});
    DrawText("p[]", (int)tblBox.x + 195, (int)ty, 11, Color{160, 175, 200, 255});
    DrawText("Est", (int)tblBox.x + 232, (int)ty, 11, Color{160, 175, 200, 255});
    ty += 16.0f;

    float rowStep = fminf(20.0f, (tblBox.height - 48.0f) / (float)std::max(1, V));
    for (int i = 0; i < V; ++i) {
        bool es_act = (i == paso.nodo_actual);
        bool es_rel = (i == paso.arista_v && paso.relajacion_exitosa);
        bool es_vis = (i < (int)paso.visitado.size() && paso.visitado[i]);

        if (es_rel) {
            DrawRectangle((int)tblBox.x + 6, (int)ty - 1, (int)tblBox.width - 12, (int)rowStep, Color{56, 189, 248, 70});
        } else if (es_act) {
            DrawRectangle((int)tblBox.x + 6, (int)ty - 1, (int)tblBox.width - 12, (int)rowStep, Color{251, 191, 36, 55});
        }

        char nTxt[32];
        std::string shortName = sys.escenario.nodos[i].nombre.substr(0, 11);
        std::snprintf(nTxt, sizeof(nTxt), "%2d %s", i, shortName.c_str());

        char dTxt[16];
        if (i < (int)paso.dist.size() && paso.dist[i] < INF_DIST * 0.5) {
            std::snprintf(dTxt, sizeof(dTxt), "%.1f", paso.dist[i]);
        } else {
            std::snprintf(dTxt, sizeof(dTxt), "INF");
        }

        char pTxt[12];
        int pred = (i < (int)paso.p.size()) ? paso.p[i] : -1;
        if (pred >= 0) std::snprintf(pTxt, sizeof(pTxt), "%d", pred);
        else           std::snprintf(pTxt, sizeof(pTxt), "-");

        const char* estTxt = es_vis ? "OK" : (en_pq[i] ? "PQ" : "--");
        Color estCol = es_vis ? Color{72, 199, 142, 255}
                              : (en_pq[i] ? Color{129, 140, 248, 255} : Color{110, 125, 150, 255});

        DrawText(nTxt, (int)tblBox.x + 10, (int)ty + 2, 11, WHITE);
        DrawText(dTxt, (int)tblBox.x + 125, (int)ty + 2, 11, Color{253, 224, 71, 255});
        DrawText(pTxt, (int)tblBox.x + 198, (int)ty + 2, 11, Color{190, 206, 230, 255});
        DrawText(estTxt, (int)tblBox.x + 232, (int)ty + 2, 11, estCol);
        ty += rowStep;
    }

    // --- Pie de explicacion ---
    Rectangle pieArea = {area.x + 16.0f, area.y + area.height - pieH - 10.0f, area.width - 32.0f, pieH};
    Color acento = (paso.fase == FaseDijkstra::RelajarArista)
                       ? Color{56, 189, 248, 255}
                       : ((paso.fase == FaseDijkstra::Finalizado) ? Color{72, 199, 142, 255}
                                                                  : Color{251, 191, 36, 255});
    dibujar_pie_explicacion(pieArea, paso.titulo, paso.descripcion,
                            sys.player_dijkstra.paso_actual, sys.player_dijkstra.total_pasos, acento);
}

} // namespace logistica::ui
