// Motor generador de P.Midi: 5 melodías de 8 compases a partir de las reglas.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "historial.h"
#include "melodia.h"
#include "reglas.h"

namespace pmidi {

struct Peticion {
    std::string estilo = "trap";        // id del estilo o "ninguno"
    std::string productor = "ninguno";  // id del productor o "ninguno"
    int tonica = 0;                     // 0..11 (C = 0)
    std::string escala = "auto";        // "auto" = según estilo
    double bpm = 140;                   // tempo del proyecto de FL
    int nota_min = -1, nota_max = -1;   // rango del usuario en MIDI; -1 = el del perfil
    double variedad = 0.5;              // 0..1
    double swing = -1;                  // % tipo MPC (50 = recto); -1 = el del perfil
    double humanizar = -1;              // factor sobre el perfil (1 = el del perfil); -1 = 1
    uint64_t semilla = 1;
    // "acordes": progresión con ritmo, arpegios y notas complementarias (concepto de P.P., 2 dic. 2026).
    // "linea": la línea melódica de una nota de la primera versión. [REVISAR: borrar si P.P. no la quiere]
    std::string modo = "acordes";
};

struct Resultado {
    std::vector<Melodia> opciones;  // siempre kOpciones
    Perfil perfil;                  // perfil final usado
    double bpm_efectivo = 0;        // tempo con el que encaja el estilo (mitad o doble si hace falta)
    std::string aviso;              // vacío si todo bien
};

class Generador {
public:
    explicit Generador(const Reglas& reglas) : reglas_(reglas) {}

    // Genera las 5 opciones. Si hay historial, descarta lo que ya salió o se parece
    // demasiado, y añade al historial las nuevas.
    Resultado generar(const Peticion& p, Historial* historial = nullptr) const;

private:
    const Reglas& reglas_;
};

}  // namespace pmidi
