#include "raylib.h"
#include "imgui.h"
#include "rlImGui.h"

#include "core/Escenarios.hpp"
#include "core/SistemaLogistico.hpp"
#include "ui/UiCommon.hpp"
#include "ui/VistaSegmentTree.hpp"
#include "ui/VistaBusquedaBinaria.hpp"
#include "ui/VistaDijkstra.hpp"

#include <cstdio>

namespace {

enum class ModuloActivo {
    Resumen = 0,
    SegmentTree = 1,
    BalanceoCarga = 2,
    Dijkstra = 3
};

void cargar_fuente_imgui() {
    ImGuiIO& io = ImGui::GetIO();
    ImFontConfig cfg;
    cfg.SizePixels = 15.0f;
    cfg.PixelSnapH = true;
    io.Fonts->AddFontDefaultVector(&cfg);
}

void aplicar_estilo_imgui() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 5.0f;
    style.GrabRounding = 4.0f;
    style.TabRounding = 5.0f;
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.FramePadding = ImVec2(8.0f, 4.5f);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg]         = ImVec4(0.10f, 0.12f, 0.16f, 0.96f);
    colors[ImGuiCol_Header]           = ImVec4(0.20f, 0.42f, 0.72f, 0.65f);
    colors[ImGuiCol_HeaderHovered]    = ImVec4(0.26f, 0.52f, 0.85f, 0.85f);
    colors[ImGuiCol_Button]           = ImVec4(0.18f, 0.38f, 0.65f, 0.85f);
    colors[ImGuiCol_ButtonHovered]    = ImVec4(0.25f, 0.50f, 0.82f, 1.00f);
    colors[ImGuiCol_ButtonActive]     = ImVec4(0.14f, 0.30f, 0.55f, 1.00f);
    colors[ImGuiCol_FrameBg]          = ImVec4(0.16f, 0.19f, 0.25f, 1.00f);
    colors[ImGuiCol_TitleBgActive]    = ImVec4(0.12f, 0.24f, 0.42f, 1.00f);
}

void dibujar_mapa_despacho_integrado(const logistica::SistemaLogistico& sys, Rectangle area,
                                     int filtro_repartidor) {
    const auto& esc = sys.escenario;
    DrawRectangleRounded(area, 0.03f, 8, Color{20, 24, 34, 255});
    DrawRectangleRoundedLinesEx(area, 0.03f, 8, 1.5f, Color{55, 68, 92, 255});

    DrawText("Mapa de Despacho Integrado (Rutas Optimas por Repartidor)",
             (int)area.x + 18, (int)area.y + 12, 16, Color{225, 234, 248, 255});

    // Leyenda de repartidores en la esquina superior derecha
    float lx = area.x + 18.0f;
    float ly = area.y + 35.0f;
    for (int r = 0; r < (int)sys.resumen_despacho.despachos.size(); ++r) {
        const auto& d = sys.resumen_despacho.despachos[r];
        char tag[32];
        std::snprintf(tag, sizeof(tag), "Rep %d (%.0fm)", d.repartidor_id, d.tiempo_estimado_total);
        Color col = logistica::ui::color_repartidor(r);
        if (filtro_repartidor != -1 && filtro_repartidor != r) col.a = 70;
        logistica::ui::dibujar_badge(lx, ly, tag, col, Color{12, 16, 24, 255}, 11);
        lx += MeasureText(tag, 11) + 24.0f;
    }

    Rectangle grafo = {area.x + 30.0f, area.y + 66.0f, area.width - 60.0f, area.height - 92.0f};
    auto pos_nodo = [&](int id) -> Vector2 {
        return {grafo.x + esc.nodos[id].x * grafo.width, grafo.y + esc.nodos[id].y * grafo.height};
    };

    // Aristas base atenuadas
    for (const auto& e : esc.aristas) {
        DrawLineEx(pos_nodo(e.origen), pos_nodo(e.destino), 1.6f, Color{65, 78, 102, 110});
    }

    // Rutas optimas de cada repartidor
    for (int r = 0; r < (int)sys.resumen_despacho.despachos.size(); ++r) {
        if (filtro_repartidor != -1 && filtro_repartidor != r) continue;
        const auto& desp = sys.resumen_despacho.despachos[r];
        Color col = logistica::ui::color_repartidor(r);
        float offset = (filtro_repartidor == -1) ? ((float)r - 1.5f) * 2.2f : 0.0f;

        for (const auto& ruta : desp.rutas_destinos) {
            if (!ruta.alcanzable || ruta.camino.size() < 2) continue;
            for (size_t i = 0; i + 1 < ruta.camino.size(); ++i) {
                Vector2 a = pos_nodo(ruta.camino[i]);
                Vector2 b = pos_nodo(ruta.camino[i + 1]);
                a.y += offset;
                b.y += offset;
                DrawLineEx(a, b, 3.2f, col);
            }
        }
    }

    // Nodos del mapa
    for (const auto& n : esc.nodos) {
        Vector2 pos = pos_nodo(n.id);
        Color relleno = n.es_almacen ? Color{56, 189, 248, 255} : Color{99, 102, 241, 255};
        float radio = n.es_almacen ? 16.0f : 12.0f;

        DrawCircleV(pos, radio + 2.0f, Color{15, 19, 28, 255});
        DrawCircleV(pos, radio, relleno);

        char idTxt[8];
        std::snprintf(idTxt, sizeof(idTxt), "%d", n.id);
        int tw = MeasureText(idTxt, 12);
        DrawText(idTxt, (int)(pos.x - tw * 0.5f), (int)(pos.y - 6.0f), 12, WHITE);
        int nw = MeasureText(n.nombre.c_str(), 10);
        DrawText(n.nombre.c_str(), (int)(pos.x - nw * 0.5f), (int)(pos.y + radio + 3.0f), 10, Color{195, 208, 228, 255});
    }
}

void dibujar_resumen_integrado(const logistica::SistemaLogistico& sys, Rectangle area,
                               int filtro_repartidor) {
    DrawRectangleRounded(area, 0.02f, 8, Color{18, 22, 32, 255});
    DrawRectangleRoundedLinesEx(area, 0.02f, 8, 1.5f, Color{52, 66, 90, 255});

    int x = (int)area.x + 24;
    int y = (int)area.y + 18;
    DrawText("Sistema de Optimizacion Logistica y Despacho Urbano", x, y, 22, Color{240, 245, 255, 255});
    DrawText("Flujo Integrado Completo: Segment Tree -> Busqueda Binaria -> Dijkstra",
             x, y + 30, 14, Color{96, 195, 245, 255});

    const auto& res = sys.resumen_despacho;
    float cardW = (area.width - 88.0f) / 3.0f;
    float cardY = area.y + 82.0f;
    float cardH = 152.0f;

    // Card 1: Segment Tree
    {
        Rectangle c = {area.x + 24.0f, cardY, cardW, cardH};
        DrawRectangleRounded(c, 0.08f, 6, Color{26, 32, 46, 255});
        DrawRectangleRoundedLinesEx(c, 0.08f, 6, 1.6f, Color{56, 189, 248, 255});
        DrawText("1. Segment Tree  O(log N)", (int)c.x + 14, (int)c.y + 12, 15, Color{56, 189, 248, 255});

        char l1[64], l2[64], l3[64], l4[64];
        std::snprintf(l1, sizeof(l1), "Rango consultado: [%d, %d]", res.rango_l, res.rango_r);
        std::snprintf(l2, sizeof(l2), "Total pedidos (sum): %d", res.demanda_rango.suma);
        std::snprintf(l3, sizeof(l3), "Pico maximo (max): %d", res.demanda_rango.maximo);
        std::snprintf(l4, sizeof(l4), "K sugerido: %d repartidores", res.k_sugerido);

        DrawText(l1, (int)c.x + 14, (int)c.y + 42, 13, Color{215, 226, 244, 255});
        DrawText(l2, (int)c.x + 14, (int)c.y + 66, 13, Color{215, 226, 244, 255});
        DrawText(l3, (int)c.x + 14, (int)c.y + 90, 13, Color{215, 226, 244, 255});
        DrawText(l4, (int)c.x + 14, (int)c.y + 114, 13, Color{110, 231, 183, 255});
    }

    // Card 2: Busqueda Binaria
    {
        Rectangle c = {area.x + 24.0f + (cardW + 20.0f), cardY, cardW, cardH};
        DrawRectangleRounded(c, 0.08f, 6, Color{26, 32, 46, 255});
        DrawRectangleRoundedLinesEx(c, 0.08f, 6, 1.6f, Color{129, 140, 248, 255});
        DrawText("2. Busqueda Binaria  O(M log S)", (int)c.x + 14, (int)c.y + 12, 15, Color{129, 140, 248, 255});

        char l1[64], l2[64], l3[64], l4[64];
        std::snprintf(l1, sizeof(l1), "Pedidos M = %d | K = %d", (int)sys.escenario.pedidos.size(), res.k_utilizado);
        std::snprintf(l2, sizeof(l2), "Rango: [%d, %d]", res.balanceo.low_inicial, res.balanceo.high_inicial);
        std::snprintf(l3, sizeof(l3), "Capacidad optima C*: %d", res.balanceo.capacidad_optima);
        std::snprintf(l4, sizeof(l4), "Iteraciones binarias: %d", res.balanceo.iteraciones);

        DrawText(l1, (int)c.x + 14, (int)c.y + 42, 13, Color{215, 226, 244, 255});
        DrawText(l2, (int)c.x + 14, (int)c.y + 66, 13, Color{215, 226, 244, 255});
        DrawText(l3, (int)c.x + 14, (int)c.y + 90, 13, Color{253, 224, 71, 255});
        DrawText(l4, (int)c.x + 14, (int)c.y + 114, 13, Color{180, 196, 220, 255});
    }

    // Card 3: Dijkstra
    {
        Rectangle c = {area.x + 24.0f + 2.0f * (cardW + 20.0f), cardY, cardW, cardH};
        DrawRectangleRounded(c, 0.08f, 6, Color{26, 32, 46, 255});
        DrawRectangleRoundedLinesEx(c, 0.08f, 6, 1.6f, Color{72, 199, 142, 255});
        DrawText("3. Dijkstra  O((V+E) log V)", (int)c.x + 14, (int)c.y + 12, 15, Color{72, 199, 142, 255});

        char l1[64], l2[64], l3[64], l4[64];
        std::snprintf(l1, sizeof(l1), "Grafo: V=%d nodos, E=%d calles", (int)sys.escenario.nodos.size(), (int)sys.escenario.aristas.size());
        std::snprintf(l2, sizeof(l2), "Origen: Almacen Central (%d)", sys.escenario.nodo_almacen);
        std::snprintf(l3, sizeof(l3), "Nodos procesados: %d", sys.router.obtener_nodos_procesados());
        std::snprintf(l4, sizeof(l4), "Relajaciones exitosas: %d", sys.router.obtener_relajaciones());

        DrawText(l1, (int)c.x + 14, (int)c.y + 42, 13, Color{215, 226, 244, 255});
        DrawText(l2, (int)c.x + 14, (int)c.y + 66, 13, Color{215, 226, 244, 255});
        DrawText(l3, (int)c.x + 14, (int)c.y + 90, 13, Color{215, 226, 244, 255});
        DrawText(l4, (int)c.x + 14, (int)c.y + 114, 13, Color{110, 231, 183, 255});
    }

    Rectangle miniMapa = {
        area.x + 24.0f,
        cardY + cardH + 16.0f,
        area.width - 48.0f,
        area.height - (cardH + 116.0f)
    };
    if (miniMapa.height > 150.0f) {
        dibujar_mapa_despacho_integrado(sys, miniMapa, filtro_repartidor);
    }
}

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1340, 800, "Sistema de Optimizacion Logistica y Despacho Urbano - Algoritmica II");
    SetWindowMinSize(1080, 680);
    SetTargetFPS(60);

    rlImGuiSetLoadFontsCallback(cargar_fuente_imgui);
    rlImGuiSetup(true);
    aplicar_estilo_imgui();

    logistica::SistemaLogistico sistema;
    int escenario_idx = 0;
    int filtro_rep_resumen = -1; // -1 = Todos los repartidores
    sistema.cargar_escenario(logistica::crear_escenario_hora_pico());

    logistica::ui::VistaSegmentTree vista_st;
    logistica::ui::VistaBusquedaBinaria vista_bb;
    logistica::ui::VistaDijkstra vista_dijkstra;
    vista_st.sincronizar(sistema);
    vista_bb.sincronizar(sistema);
    vista_dijkstra.sincronizar(sistema);

    ModuloActivo modulo = ModuloActivo::Resumen;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        sistema.player_st.actualizar(dt);
        sistema.player_bb.actualizar(dt);
        sistema.player_dijkstra.actualizar(dt);

        int winW = GetScreenWidth();
        int winH = GetScreenHeight();
        const float sidebarW = 340.0f;

        BeginDrawing();
        ClearBackground(Color{13, 16, 23, 255});

        Rectangle canvasArea = {
            sidebarW + 14.0f,
            14.0f,
            (float)winW - sidebarW - 28.0f,
            (float)winH - 28.0f
        };

        switch (modulo) {
            case ModuloActivo::Resumen:
                dibujar_resumen_integrado(sistema, canvasArea, filtro_rep_resumen);
                break;
            case ModuloActivo::SegmentTree:
                vista_st.dibujar_canvas(sistema, canvasArea);
                break;
            case ModuloActivo::BalanceoCarga:
                vista_bb.dibujar_canvas(sistema, canvasArea);
                break;
            case ModuloActivo::Dijkstra:
                vista_dijkstra.dibujar_canvas(sistema, canvasArea);
                break;
        }

        rlImGuiBegin();

        ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(sidebarW - 10.0f, (float)winH - 20.0f), ImGuiCond_Always);
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse;

        ImGui::Begin("Panel de Control", nullptr, flags);

        ImGui::TextColored(ImVec4(0.35f, 0.78f, 0.98f, 1.0f), "DESPACHO URBANO");
        ImGui::TextDisabled("Algoritmica II - UPB (C++17)");
        ImGui::Separator();

        const char* escenarios[] = {"Turno Manana (Hora Pico, N=16)", "Turno Tarde (Normal, N=8)"};
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::Combo("##escenario", &escenario_idx, escenarios, 2)) {
            sistema.cargar_escenario(escenario_idx == 0
                                         ? logistica::crear_escenario_hora_pico()
                                         : logistica::crear_escenario_dia_normal());
            filtro_rep_resumen = -1;
            vista_st.sincronizar(sistema);
            vista_bb.sincronizar(sistema);
            vista_dijkstra.sincronizar(sistema);
        }

        ImGui::Spacing();
        auto boton_modulo = [&](const char* label, ModuloActivo m) {
            bool activo = (modulo == m);
            if (activo) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.56f, 0.40f, 1.0f));
            }
            if (ImGui::Button(label, ImVec2(-1.0f, 29.0f))) {
                modulo = m;
            }
            if (activo) {
                ImGui::PopStyleColor();
            }
        };

        boton_modulo("Resumen / Flujo Integrado", ModuloActivo::Resumen);
        boton_modulo("1. Demanda (Segment Tree)", ModuloActivo::SegmentTree);
        boton_modulo("2. Carga (Busqueda Binaria)", ModuloActivo::BalanceoCarga);
        boton_modulo("3. Rutas (Grafo + Dijkstra)", ModuloActivo::Dijkstra);

        ImGui::Spacing();
        ImGui::Separator();

        switch (modulo) {
            case ModuloActivo::Resumen: {
                ImGui::TextWrapped("%s", sistema.escenario.descripcion.c_str());
                ImGui::Spacing();
                if (ImGui::Button("Ejecutar Flujo Completo (1 -> 2 -> 3)", ImVec2(-1.0f, 34.0f))) {
                    sistema.ejecutar_flujo_completo(sistema.rango_consulta_l, sistema.rango_consulta_r, true, true);
                    sistema.player_st.ir_al_final();
                    sistema.player_bb.ir_al_final();
                    sistema.player_dijkstra.ir_al_final();
                    filtro_rep_resumen = -1;
                    vista_st.sincronizar(sistema);
                    vista_bb.sincronizar(sistema);
                    vista_dijkstra.sincronizar(sistema);
                }

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Text("Filtrar Rutas en el Mapa:");
                if (ImGui::Selectable("Todos los repartidores", filtro_rep_resumen == -1)) {
                    filtro_rep_resumen = -1;
                }
                for (int r = 0; r < (int)sistema.resumen_despacho.despachos.size(); ++r) {
                    const auto& desp = sistema.resumen_despacho.despachos[r];
                    char line[96];
                    std::snprintf(line, sizeof(line), "Rep %d: %d ped | carga %d | %.1f min",
                                  desp.repartidor_id,
                                  (int)desp.indices_pedidos.size(),
                                  desp.carga_total,
                                  desp.tiempo_estimado_total);
                    if (ImGui::Selectable(line, filtro_rep_resumen == r)) {
                        filtro_rep_resumen = r;
                    }
                }

                // Detalle de pedidos y destinos del repartidor seleccionado
                if (filtro_rep_resumen >= 0 &&
                    filtro_rep_resumen < (int)sistema.resumen_despacho.despachos.size()) {
                    const auto& desp = sistema.resumen_despacho.despachos[filtro_rep_resumen];
                    int n_nodos = (int)sistema.escenario.nodos.size();

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::TextColored(ImVec4(0.45f, 0.88f, 0.98f, 1.0f),
                                       "Detalle Repartidor %d:", desp.repartidor_id);

                    ImGui::BeginChild("##detalle_rep_resumen", ImVec2(-1.0f, 210.0f), ImGuiChildFlags_Borders);
                    ImGui::Text("Pedidos asignados (%d):", (int)desp.indices_pedidos.size());
                    for (int pidx : desp.indices_pedidos) {
                        if (pidx < 0 || pidx >= (int)sistema.escenario.pedidos.size()) continue;
                        const auto& p = sistema.escenario.pedidos[pidx];
                        std::string nom = (p.nodo_destino >= 0 && p.nodo_destino < n_nodos)
                                              ? sistema.escenario.nodos[p.nodo_destino].nombre
                                              : "?";
                        ImGui::BulletText("%s (w=%d) -> [%d] %s",
                                          p.codigo.c_str(), p.peso, p.nodo_destino, nom.c_str());
                    }

                    ImGui::Spacing();
                    ImGui::Text("Destinos y rutas optimas:");
                    for (const auto& ruta : desp.rutas_destinos) {
                        std::string nom = (ruta.destino >= 0 && ruta.destino < n_nodos)
                                              ? sistema.escenario.nodos[ruta.destino].nombre
                                              : "?";
                        if (ruta.alcanzable) {
                            ImGui::TextColored(ImVec4(0.45f, 0.92f, 0.65f, 1.0f), "[%d] %s (%.1f min)",
                                               ruta.destino, nom.c_str(), ruta.tiempo_total);
                            std::string sec;
                            for (size_t k = 0; k < ruta.camino.size(); ++k) {
                                if (k > 0) sec += " -> ";
                                sec += std::to_string(ruta.camino[k]);
                            }
                            ImGui::TextDisabled("  %s", sec.c_str());
                        } else {
                            ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.35f, 1.0f), "[%d] %s (inalcanzable)",
                                               ruta.destino, nom.c_str());
                        }
                    }
                    ImGui::EndChild();
                }
                break;
            }
            case ModuloActivo::SegmentTree:
                if (vista_st.dibujar_panel(sistema)) {
                    vista_bb.sincronizar(sistema);
                    modulo = ModuloActivo::BalanceoCarga;
                }
                break;
            case ModuloActivo::BalanceoCarga:
                if (vista_bb.dibujar_panel(sistema)) {
                    vista_dijkstra.sincronizar(sistema);
                    modulo = ModuloActivo::Dijkstra;
                }
                break;
            case ModuloActivo::Dijkstra:
                vista_dijkstra.dibujar_panel(sistema);
                break;
        }

        ImGui::End();

        rlImGuiEnd();
        EndDrawing();
    }

    rlImGuiShutdown();
    CloseWindow();
    return 0;
}
