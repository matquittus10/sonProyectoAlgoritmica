#include "UiCommon.hpp"

#include <cstdio>

namespace logistica::ui {

Color color_repartidor(int idx) {
    static const Color paleta[8] = {
        Color{56, 189, 248, 255},  // Sky
        Color{129, 140, 248, 255}, // Indigo
        Color{72, 199, 142, 255},  // Emerald
        Color{251, 191, 36, 255},  // Amber
        Color{244, 114, 182, 255}, // Pink
        Color{167, 139, 250, 255}, // Violet
        Color{45, 212, 191, 255},  // Teal
        Color{251, 146, 60, 255}   // Orange
    };
    if (idx < 0) idx = 0;
    return paleta[idx % 8];
}

void dibujar_controles_reproductor(const char* id_sufijo,
                                   ReproductorAnimacion& player,
                                   const std::string& titulo_paso,
                                   const std::string& desc_paso) {
    ImGui::PushID(id_sufijo);
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.35f, 0.85f, 0.65f, 1.0f), "Animacion Paso a Paso");

    if (!player.tiene_pasos()) {
        ImGui::TextDisabled("Ejecuta una operacion para animar.");
        ImGui::PopID();
        return;
    }

    float avail = ImGui::GetContentRegionAvail().x;
    float btnW = (avail - 16.0f) / 5.0f;
    if (btnW < 36.0f) btnW = 36.0f;

    if (ImGui::Button("|<", ImVec2(btnW, 28.0f))) player.reiniciar();
    ImGui::SameLine(0, 4.0f);
    if (ImGui::Button("<", ImVec2(btnW, 28.0f))) player.anterior();
    ImGui::SameLine(0, 4.0f);

    if (player.reproduciendo) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.75f, 0.45f, 0.15f, 1.0f));
        if (ImGui::Button("||", ImVec2(btnW, 28.0f))) player.alternar_play();
        ImGui::PopStyleColor();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.56f, 0.36f, 1.0f));
        if (ImGui::Button("Play", ImVec2(btnW, 28.0f))) player.alternar_play();
        ImGui::PopStyleColor();
    }

    ImGui::SameLine(0, 4.0f);
    if (ImGui::Button(">", ImVec2(btnW, 28.0f))) player.siguiente();
    ImGui::SameLine(0, 4.0f);
    if (ImGui::Button(">|", ImVec2(btnW, 28.0f))) player.ir_al_final();

    int paso_ui = player.paso_actual + 1;
    char fmt[32];
    std::snprintf(fmt, sizeof(fmt), "Paso %%d / %d", player.total_pasos);
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::SliderInt("##paso", &paso_ui, 1, player.total_pasos, fmt)) {
        player.reproduciendo = false;
        player.ir_a(paso_ui - 1);
    }

    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderFloat("##vel", &player.velocidad, 0.5f, 12.0f, "Velocidad: %.1f pasos/s");

    ImGui::BeginChild("##desc_paso", ImVec2(-1.0f, 92.0f), ImGuiChildFlags_Borders);
    ImGui::TextColored(ImVec4(0.95f, 0.85f, 0.45f, 1.0f), "%s", titulo_paso.c_str());
    ImGui::TextWrapped("%s", desc_paso.c_str());
    ImGui::EndChild();

    ImGui::PopID();
}

void dibujar_badge(float x, float y, const char* texto, Color fondo, Color texto_col, int font_size) {
    int tw = MeasureText(texto, font_size);
    Rectangle r = {x, y, (float)tw + 16.0f, (float)font_size + 8.0f};
    DrawRectangleRounded(r, 0.35f, 6, fondo);
    DrawText(texto, (int)(x + 8.0f), (int)(y + 4.0f), font_size, texto_col);
}

void dibujar_pie_explicacion(Rectangle area, const std::string& titulo, const std::string& descripcion,
                             int paso_actual, int total_pasos, Color acento) {
    DrawRectangleRounded(area, 0.14f, 6, Color{24, 30, 42, 255});
    DrawRectangleRoundedLinesEx(area, 0.14f, 6, 1.5f, acento);

    char badge[32];
    std::snprintf(badge, sizeof(badge), "PASO %d / %d", paso_actual + 1, total_pasos > 0 ? total_pasos : 1);
    dibujar_badge(area.x + 12.0f, area.y + 10.0f, badge, acento, Color{12, 16, 24, 255}, 12);

    DrawText(titulo.c_str(), (int)(area.x + 124.0f), (int)(area.y + 12.0f), 15, Color{242, 246, 255, 255});

    // Truncar suavemente si es muy larga para la linea inferior
    int maxChars = (int)((area.width - 28.0f) / 7.2f);
    std::string linea = descripcion;
    if (maxChars > 10 && (int)linea.size() > maxChars) {
        linea = linea.substr(0, maxChars - 3) + "...";
    }
    DrawText(linea.c_str(), (int)(area.x + 14.0f), (int)(area.y + 38.0f), 13, Color{190, 204, 224, 255});
}

} // namespace logistica::ui
