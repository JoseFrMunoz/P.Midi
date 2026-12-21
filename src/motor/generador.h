// Motor generador de P.Midi: 3 opciones de 8 compases de acordes (estructura 4 + 4 de los MIDI de P.P.).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "historial.h"
#include "melodia.h"
#include "reglas.h"

namespace pmidi {

struct Peticion {
    std::string estilo = "trap";  // trap, rage_synth, piano_emocional
    int tonica = 0;               // 0..11 (C = 0); escala menor natural
    double bpm = 140;             // tempo del proyecto de FL (va dentro del MIDI)
    uint64_t semilla = 1;
};

struct Resultado {
    std::vector<Opcion> opciones;  // siempre kOpciones
    std::string aviso;             // vacío si todo bien
};

class Generador {
public:
    explicit Generador(const Reglas& reglas) : reglas_(reglas) {}

    // Genera las 3 opciones, con progresiones distintas entre sí. Si hay historial, descarta lo que ya
    // salió o se parece demasiado, y añade las nuevas.
    Resultado generar(const Peticion& p, Historial* historial = nullptr) const;

private:
    const Reglas& reglas_;
};

}  // namespace pmidi
