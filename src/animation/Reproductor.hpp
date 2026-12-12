#pragma once

#include <bits/stdc++.h>

namespace logistica {

using namespace std;

// Controlador unificado de reproduccion paso a paso para los 3 modulos
struct ReproductorAnimacion {
    int paso_actual = 0;
    int total_pasos = 0;
    bool reproduciendo = false;
    float velocidad = 2.5f; // Pasos por segundo
    float acumulador = 0.0f;

    void cargar(int num_pasos, bool auto_play = true) {
        total_pasos = max(0, num_pasos);
        paso_actual = 0;
        acumulador = 0.0f;
        reproduciendo = auto_play && (total_pasos > 1);
    }

    void actualizar(float dt) {
        if (!reproduciendo || total_pasos <= 1) return;
        acumulador += dt * velocidad;
        while (acumulador >= 1.0f) {
            acumulador -= 1.0f;
            if (paso_actual + 1 < total_pasos) {
                paso_actual++;
            } else {
                reproduciendo = false;
                acumulador = 0.0f;
                break;
            }
        }
    }

    void alternar_play() {
        if (total_pasos <= 1) return;
        if (!reproduciendo && paso_actual >= total_pasos - 1) {
            paso_actual = 0;
            acumulador = 0.0f;
        }
        reproduciendo = !reproduciendo;
    }

    void siguiente() {
        reproduciendo = false;
        if (paso_actual + 1 < total_pasos) paso_actual++;
    }

    void anterior() {
        reproduciendo = false;
        if (paso_actual > 0) paso_actual--;
    }

    void reiniciar() {
        reproduciendo = false;
        paso_actual = 0;
        acumulador = 0.0f;
    }

    void ir_al_final() {
        reproduciendo = false;
        if (total_pasos > 0) paso_actual = total_pasos - 1;
        acumulador = 0.0f;
    }

    void ir_a(int idx) {
        if (total_pasos <= 0) {
            paso_actual = 0;
            return;
        }
        paso_actual = max(0, min(idx, total_pasos - 1));
    }

    bool tiene_pasos() const {
        return total_pasos > 0;
    }
};

} // namespace logistica
