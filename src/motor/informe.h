// Cifras de una opción frente al perfil de su estilo, para comprobar que el motor cumple las reglas.
#pragma once

#include <string>

#include "melodia.h"
#include "reglas.h"

namespace pmidi {

struct Metricas {
    int acordes = 0;               // acordes de la progresión
    int distintosEnA = 0;          // acordes distintos (grado y tipo) en los compases 1–4
    int compasesPartidos = 0;      // compases con dos acordes
    int compasesIgualesEnA2 = 0;   // compases 5–8 con la misma armonía que su compás de 1–4
    int maxTiemposAcorde = 0;
    double golpesPorCompas = 0;
    int notasFueraDeEscala = 0;
    int grave = 127, agudo = 0;    // MIDI
    double notasPorAcorde = 0;     // media de notas del voicing
    double pctColor = 0;           // % de acordes con 7.ª, 9.ª, 11.ª o 13.ª
};

Metricas medir(const Opcion& o);

}  // namespace pmidi
