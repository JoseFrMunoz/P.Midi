#pragma once
// Registro de diagnóstico. Solo se activa si la variable de entorno PMIDI_TRAZA apunta a un archivo.
// No instala manejadores de fallos: quedarían colgando al descargar el plugin.
// Sirve para ver dónde se para el plugin en máquinas sin depurador (CI de Windows, el PC de P.P.).
#include <juce_events/juce_events.h>

namespace pmidi {

void trazaIniciar();
void traza(const char* texto);

struct TrazaAmbito {
    explicit TrazaAmbito(const char* n) : nombre(n) { traza((juce::String(nombre) + " +").toRawUTF8()); }
    ~TrazaAmbito() { traza((juce::String(nombre) + " -").toRawUTF8()); }
    const char* nombre;
};

}  // namespace pmidi

#define PMIDI_TRAZA(texto) ::pmidi::traza(texto)
#define PMIDI_AMBITO(nombre) const ::pmidi::TrazaAmbito pmidiAmbito_(nombre)
