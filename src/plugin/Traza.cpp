#include "Traza.h"

#include <cstdio>
#include <mutex>

namespace pmidi {

namespace {

std::FILE* archivo() {
    static std::FILE* f = [] {
        const auto ruta = juce::SystemStats::getEnvironmentVariable("PMIDI_TRAZA", {});
        if (ruta.isEmpty()) return static_cast<std::FILE*>(nullptr);
        return std::fopen(ruta.toRawUTF8(), "a");
    }();
    return f;
}

std::mutex& cerrojo() {
    static std::mutex m;
    return m;
}

void escribir(const char* texto) {
    auto* f = archivo();
    if (!f) return;
    const std::lock_guard<std::mutex> l(cerrojo());
    const bool mensajes = juce::MessageManager::getInstanceWithoutCreating() != nullptr &&
                          juce::MessageManager::getInstanceWithoutCreating()->isThisTheMessageThread();
    std::fprintf(f, "%10.3f %s %s\n", juce::Time::getMillisecondCounterHiRes() / 1000.0, mensajes ? "[M]" : "[H]", texto);
    std::fflush(f);
}

}  // namespace

void trazaIniciar() {
    static std::once_flag una;
    std::call_once(una, [] { escribir("traza activa"); });
}

void traza(const char* texto) { escribir(texto); }

}  // namespace pmidi
