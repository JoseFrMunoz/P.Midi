// Teoría: nombres de notas, grados cromáticos y acordes en cifrado romano.
#pragma once

#include <string>
#include <vector>

#include "reglas.h"

namespace pmidi {

// "C", "C#", "Db"... -> 0..11. -1 si no es válido.
int tonicaDesdeTexto(const std::string& t);
std::string nombreNota(int pc);  // 0..11 -> "C", "C#"...
// Notación de FL Studio: Do central (MIDI 60) = C5.
std::string nombreNotaFL(int midi);

// Grado cromático ("1", "b2", "2", "b3", "3", "4", "#4", "b5", "5", "b6", "6", "b7", "7") -> semitonos. -1 si no.
int semitonosDeGrado(const std::string& g);

struct Acorde {
    std::string simbolo;      // tal como viene en la progresión: "bVImaj7"
    int grado = 1;            // número romano (1..7)
    int raiz = 0;             // semitonos desde la tónica
    std::vector<int> notas;   // semitonos desde la raíz (0, 3, 7, 10...)
    bool menor = false;

    // Clases de altura (0..11) relativas a la tónica.
    std::vector<int> clases() const;
};

// Lee un acorde en cifrado romano relativo a la tónica.
// Mayúscula = mayor, minúscula = menor; sufijos: 7, maj7, 9, maj9, 11, 13, ø, dim, sus, sus2, add9, #5, b9.
Acorde leerAcorde(const std::string& simbolo);

// Acorde diatónico sobre el paso `grado` (1..7) de una escala de 7 notas, con `n` notas (3 = tríada, 4 = 7.ª...).
Acorde acordeDiatonico(const Escala& e, int grado, int n);

// Si el acorde (tal como está escrito) encaja con la escala elegida. Si no encaja y la escala
// tiene 7 notas, se reconstruye diatónico sobre el mismo grado. `extra` añade notas (7.ª, 9.ª).
Acorde adaptarAcorde(const Acorde& a, const Escala& e, bool comoEscrito, int extra);

}  // namespace pmidi
