// Motor generador de P.Midi: 3 opciones de 8 compases de acordes (estructura 4 + 4 de los MIDI de P.P.).
#pragma once

#include <cstdint>
#include <functional>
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
    // Desplegable «Ajustes» (parte 3). [REVISAR: valores por defecto]
    int nota_min = 48, nota_max = 84;  // rango de los acordes en MIDI (C4–C7 en notación de FL)
    double swing = 0;                  // 0–100 %: retrasa las corcheas y semicorcheas débiles
    double humanizar = 0;              // 0–100 %: pequeñas variaciones de tiempo y velocity
    double variedad = 50;              // 0–100: 0 = pesos tal cual de P.P., 50 = maqueta v6, 100 = más variado
};

struct Resultado {
    std::vector<Opcion> opciones;  // kOpciones con generar(); hasta kLista con buscar()
    std::string aviso;             // vacío si todo bien
    int candidatas = 0;            // buscar(): opciones generadas y puntuadas
    bool cancelada = false;        // buscar(): se paró antes de acabar (opciones vacías)
};

// Búsqueda de «Generar» (parte 4): genera candidatas durante un tiempo, las puntúa con las reglas de P.P.
// (puntuacion.h) y se queda con las mejores, distintas entre sí.
struct Busqueda {
    double segundos = 2.0;  // tiempo de búsqueda (P.P., 22 dic. 2026)
    int minimo = 40;        // candidatas mínimas aunque se acabe el tiempo
    int maximo = 0;         // tope de candidatas (0 = sin tope). Con segundos = 0, salen exactamente `minimo`
    int cuantas = kLista;   // opciones de la lista (se ven 3; las 7 siguientes, en el desplegable)
    // Lista anterior. Una opción con candados (bloqueados != 0) se rehace en su mismo puesto: los compases con
    // candado se quedan como estaban y el resto sale de la mejor candidata. Si cambian el estilo o la
    // tonalidad, los candados no se aplican.
    std::vector<Opcion> anteriores;
    // Progreso (0..1) y candidatas hechas. Si devuelve false, la búsqueda se para (resultado cancelado).
    std::function<bool(double, int)> progreso;
};

class Generador {
public:
    explicit Generador(const Reglas& reglas) : reglas_(reglas) {}

    // Genera las 3 opciones, con progresiones distintas entre sí. Si hay historial, descarta lo que ya
    // salió o se parece demasiado, y añade las nuevas.
    Resultado generar(const Peticion& p, Historial* historial = nullptr) const;

    // Busca las `cuantas` mejores opciones. El historial solo se consulta (lo que ya salió no vuelve a salir);
    // añadir las nuevas es cosa de quien llama.
    Resultado buscar(const Peticion& p, const Busqueda& b, const Historial* historial = nullptr) const;

private:
    const Reglas& reglas_;
};

}  // namespace pmidi
