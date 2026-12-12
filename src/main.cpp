#include "raylib.h"
#include "imgui.h"
#include "rlImGui.h"

#include "core/Escenarios.hpp"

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
    style.ItemSpacing = ImVec2(8.0f, 7.0f);
    style.FramePadding = ImVec2(8.0f, 5.0f);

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

void dibujar_preview_mapa(const logistica::EscenarioLogistico& esc, Rectangle area) {
    DrawRectangleRounded(area, 0.03f, 8, Color{20, 24, 34, 255});
    DrawRectangleRoundedLinesEx(area, 0.03f, 8, 1.5f, Color{55, 68, 92, 255});

    DrawText("Vista previa del Mapa Urbano (Modulo 3 - Dijkstra)",
             (int)area.x + 18, (int)area.y + 14, 18, Color{220, 230, 245, 255});

    Rectangle grafo = {area.x + 28, area.y + 52, area.width - 56, area.height - 80};

    // Dibujar aristas coloreadas segun factor_trafico
    for (const auto& e : esc.aristas) {
        const auto& u = esc.nodos[e.origen];
        const auto& v = esc.nodos[e.destino];
        Vector2 p1 = {grafo.x + u.x * grafo.width, grafo.y + u.y * grafo.height};
        Vector2 p2 = {grafo.x + v.x * grafo.width, grafo.y + v.y * grafo.height};

        Color col = Color{72, 199, 142, 180}; // Fluido
        if (e.factor_trafico >= 2.0) col = Color{239, 83, 80, 200};       // Congestionado
        else if (e.factor_trafico >= 1.4) col = Color{255, 183, 77, 190}; // Moderado

        DrawLineEx(p1, p2, 2.5f, col);
    }

    // Dibujar nodos
    for (const auto& n : esc.nodos) {
        Vector2 pos = {grafo.x + n.x * grafo.width, grafo.y + n.y * grafo.height};
        Color relleno = n.es_almacen ? Color{56, 189, 248, 255} : Color{99, 102, 241, 255};
        float radio = n.es_almacen ? 16.0f : 12.0f;

        DrawCircleV(pos, radio + 2.0f, Color{15, 19, 28, 255});
        DrawCircleV(pos, radio, relleno);

        char idTxt[8];
        std::snprintf(idTxt, sizeof(idTxt), "%d", n.id);
        int tw = MeasureText(idTxt, 13);
        DrawText(idTxt, (int)(pos.x - tw / 2.0f), (int)(pos.y - 6.5f), 13, WHITE);
        DrawText(n.nombre.c_str(), (int)(pos.x - 35), (int)(pos.y + radio + 4), 11, Color{195, 208, 228, 255});
    }
}

void dibujar_preview_franjas(const logistica::EscenarioLogistico& esc, Rectangle area) {
    DrawRectangleRounded(area, 0.03f, 8, Color{20, 24, 34, 255});
    DrawRectangleRoundedLinesEx(area, 0.03f, 8, 1.5f, Color{55, 68, 92, 255});

    DrawText("Vista previa de Demanda por Franjas (Modulo 1 - Segment Tree)",
             (int)area.x + 18, (int)area.y + 14, 18, Color{220, 230, 245, 255});

    int n = (int)esc.franjas.size();
    if (n == 0) return;

    int max_ped = 1;
    for (const auto& f : esc.franjas) {
        if (f.pedidos > max_ped) max_ped = f.pedidos;
    }

    float padX = 28.0f;
    float baseY = area.y + area.height - 46.0f;
    float maxH = area.height - 115.0f;
    float barW = (area.width - padX * 2.0f) / n;

    for (int i = 0; i < n; ++i) {
        const auto& f = esc.franjas[i];
        float h = (maxH * f.pedidos) / max_ped;
        float x = area.x + padX + i * barW + 4.0f;
        float w = barW - 8.0f;
        float y = baseY - h;

        Color barCol = (f.pedidos >= max_ped * 0.8f)
                           ? Color{239, 83, 80, 230}
                           : Color{56, 189, 248, 220};

        DrawRectangleRounded(Rectangle{x, y, w, h}, 0.15f, 4, barCol);

        char valTxt[16];
        std::snprintf(valTxt, sizeof(valTxt), "%d", f.pedidos);
        DrawText(valTxt, (int)(x + w * 0.5f - MeasureText(valTxt, 12) * 0.5f), (int)(y - 16), 12, WHITE);
        DrawText(f.etiqueta.c_str(), (int)(x + 2), (int)(baseY + 8), 10, Color{180, 195, 215, 255});
    }
}

void dibujar_preview_pedidos(const logistica::EscenarioLogistico& esc, Rectangle area) {
    DrawRectangleRounded(area, 0.03f, 8, Color{20, 24, 34, 255});
    DrawRectangleRoundedLinesEx(area, 0.03f, 8, 1.5f, Color{55, 68, 92, 255});

    DrawText("Vista previa de Pedidos Pendientes (Modulo 2 - Busqueda Binaria)",
             (int)area.x + 18, (int)area.y + 14, 18, Color{220, 230, 245, 255});

    int m = (int)esc.pedidos.size();
    if (m == 0) return;

    int max_w = 1;
    for (const auto& p : esc.pedidos) {
        if (p.peso > max_w) max_w = p.peso;
    }

    float padX = 28.0f;
    float baseY = area.y + area.height - 52.0f;
    float maxH = area.height - 125.0f;
    float barW = (area.width - padX * 2.0f) / m;

    for (int i = 0; i < m; ++i) {
        const auto& p = esc.pedidos[i];
        float h = (maxH * p.peso) / max_w;
        float x = area.x + padX + i * barW + 5.0f;
        float w = barW - 10.0f;
        float y = baseY - h;

        DrawRectangleRounded(Rectangle{x, y, w, h}, 0.15f, 4, Color{129, 140, 248, 230});

        char valTxt[16];
        std::snprintf(valTxt, sizeof(valTxt), "%d", p.peso);
        DrawText(valTxt, (int)(x + w * 0.5f - MeasureText(valTxt, 12) * 0.5f), (int)(y - 16), 12, WHITE);
        DrawText(p.codigo.c_str(), (int)(x + 2), (int)(baseY + 8), 10, Color{180, 195, 215, 255});
    }
}

void dibujar_resumen_arquitectura(const logistica::EscenarioLogistico& esc, Rectangle area) {
    DrawRectangleRounded(area, 0.03f, 8, Color{20, 24, 34, 255});
    DrawRectangleRoundedLinesEx(area, 0.03f, 8, 1.5f, Color{55, 68, 92, 255});

    int x = (int)area.x + 26;
    int y = (int)area.y + 24;
    DrawText("Sistema de Optimizacion Logistica y Despacho Urbano", x, y, 24, Color{240, 245, 255, 255});
    DrawText("Etapa 1 lista: Estructura C++17 + Raylib 5.5 + Dear ImGui + Modelos Base", x, y + 34, 15, Color{96, 195, 245, 255});

    const char* titulos[3] = {
        "Modulo 1: Segment Tree",
        "Modulo 2: Busqueda Binaria",
        "Modulo 3: Dijkstra con Trafico"
    };
    const char* desc[3] = {
        "Monitoreo de demanda en\ntiempo real: suma y pico\nmaximo en [L, R].\nComplejidad: O(log N)",
        "Balanceo contiguo de M\npedidos en K repartidores\nminimizando carga max.\nComplejidad: O(M log sum)",
        "Calculo de ruta optima\ndesde Almacen Central\ncon factor de trafico.\nComplejidad: O((V+E) log V)"
    };
    Color acentos[3] = {
        Color{56, 189, 248, 255},
        Color{129, 140, 248, 255},
        Color{72, 199, 142, 255}
    };

    float cardW = (area.width - 92.0f) / 3.0f;
    float cardY = area.y + 100.0f;
    float cardH = 190.0f;

    for (int i = 0; i < 3; ++i) {
        Rectangle card = {area.x + 26.0f + i * (cardW + 20.0f), cardY, cardW, cardH};
        DrawRectangleRounded(card, 0.08f, 6, Color{28, 34, 48, 255});
        DrawRectangleRoundedLinesEx(card, 0.08f, 6, 1.5f, acentos[i]);
        DrawText(titulos[i], (int)card.x + 14, (int)card.y + 16, 16, acentos[i]);
        DrawText(desc[i], (int)card.x + 14, (int)card.y + 48, 14, Color{210, 220, 235, 255});
    }

    Rectangle miniMapa = {area.x + 26.0f, cardY + cardH + 22.0f, area.width - 52.0f, area.height - (cardH + 148.0f)};
    if (miniMapa.height > 150.0f) {
        dibujar_preview_mapa(esc, miniMapa);
    }
}

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 760, "Sistema de Optimizacion Logistica y Despacho Urbano - Algoritmica II");
    SetWindowMinSize(1024, 640);
    SetTargetFPS(60);

    rlImGuiSetLoadFontsCallback(cargar_fuente_imgui);
    rlImGuiSetup(true);
    aplicar_estilo_imgui();

    int escenario_idx = 0;
    logistica::EscenarioLogistico escenario = logistica::crear_escenario_hora_pico();
    ModuloActivo modulo = ModuloActivo::Resumen;

    while (!WindowShouldClose()) {
        int winW = GetScreenWidth();
        int winH = GetScreenHeight();
        const float sidebarW = 310.0f;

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
                dibujar_resumen_arquitectura(escenario, canvasArea);
                break;
            case ModuloActivo::SegmentTree:
                dibujar_preview_franjas(escenario, canvasArea);
                break;
            case ModuloActivo::BalanceoCarga:
                dibujar_preview_pedidos(escenario, canvasArea);
                break;
            case ModuloActivo::Dijkstra:
                dibujar_preview_mapa(escenario, canvasArea);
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

        ImGui::Text("Escenario activo:");
        const char* escenarios[] = {"Turno Manana (Hora Pico)", "Turno Tarde (Normal)"};
        if (ImGui::Combo("##escenario", &escenario_idx, escenarios, 2)) {
            escenario = (escenario_idx == 0)
                            ? logistica::crear_escenario_hora_pico()
                            : logistica::crear_escenario_dia_normal();
        }
        ImGui::TextWrapped("%s", escenario.descripcion.c_str());

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Navegacion de Modulos:");

        auto boton_modulo = [&](const char* label, ModuloActivo m) {
            bool activo = (modulo == m);
            if (activo) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.56f, 0.42f, 1.0f));
            }
            if (ImGui::Button(label, ImVec2(-1.0f, 34.0f))) {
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
        ImGui::Text("Resumen de Datos Cargados:");
        ImGui::BulletText("Franjas horarias (N): %d", (int)escenario.franjas.size());
        ImGui::BulletText("Pedidos pendientes (M): %d", (int)escenario.pedidos.size());
        ImGui::BulletText("Repartidores (K): %d", escenario.repartidores_k);
        ImGui::BulletText("Nodos del mapa (V): %d", (int)escenario.nodos.size());
        ImGui::BulletText("Calles dirigidas (E): %d", (int)escenario.aristas.size());

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextDisabled("Estado: Etapa 1 completada.");
        ImGui::TextDisabled("Siguiente: Etapa 2 (Algoritmos).");

        ImGui::End();

        rlImGuiEnd();
        EndDrawing();
    }

    rlImGuiShutdown();
    CloseWindow();
    return 0;
}
