// Procesador del plugin: busca las opciones con el motor (en un hilo aparte, 2 s), lee el tempo de FL, toca la
// preescucha, guarda el historial en disco y los ajustes con el proyecto.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <thread>

#include "Escucha.h"
#include "generador.h"
#include "historial.h"
#include "reglas.h"
#include "serializacion.h"

namespace pmidi {

// Ajustes que elige P.P. en la ventana. Se guardan con el proyecto de FL.
struct AjustesPlugin {
    std::string estilo = "trap";
    int tonica = 9;           // La [REVISAR: tonalidad por defecto]
    int nota_min = 48, nota_max = 84;
    double swing = 0, humanizar = 0, variedad = 50;
    Sonido sonido = Sonido::Sierra;  // sonido de la preescucha
};

class Procesador : public juce::AudioProcessor, public juce::ChangeBroadcaster {
public:
    static constexpr double kSegundosBusqueda = 2.0;  // P.P., 22 dic. 2026
    static constexpr size_t kMaxHistorial = 300;      // generaciones guardadas en disco [REVISAR]

    Procesador();
    ~Procesador() override;

    // ---------------------------------------------------------------- AudioProcessor
    void prepareToPlay(double fm, int) override { escucha_.preparar(fm); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "P.Midi"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destino) override;
    void setStateInformation(const void* datos, int tam) override;

    // ---------------------------------------------------------------- para la ventana (hilo de mensajes)
    const Reglas& reglas() const { return reglas_; }
    AjustesPlugin ajustes;
    const Resultado& resultado() const { return resultado_; }
    bool hayOpciones() const { return !resultado_.opciones.empty(); }
    int numOpciones() const { return static_cast<int>(resultado_.opciones.size()); }
    const Opcion* opcion(int i) const;

    // «Generar»: busca durante 2 s en otro hilo; al acabar avisa con sendChangeMessage.
    void generar();
    bool buscando() const { return buscando_.load(); }
    double progresoBusqueda() const { return progreso_.load(); }
    int candidatasBusqueda() const { return candidatas_.load(); }

    // Candados por compás (0..7) de una opción.
    void alternarCandado(int opcion, int compas);
    void quitarCandados(int opcion);

    // Preescucha.
    void escuchar(int opcion);  // si ya suena, la para
    void pararEscucha() { escucha_.parar(); }
    int sonando() const { return escucha_.sonando(); }
    double posicionEscucha() const { return escucha_.posicion(); }

    // Historial en disco (todas las instancias del plugin lo comparten).
    const std::vector<Generacion>& historialDisco() const { return generaciones_; }
    void recuperar(size_t generacion);
    void borrarHistorial();

    // Tempo leído de FL; 0 si el anfitrión no lo da (versión independiente).
    double bpmAnfitrion() const { return bpm_.load(); }
    double bpmParaMidi() const { return bpmAnfitrion() > 0 ? bpmAnfitrion() : 140.0; }

    // Escribe la opción en un .mid temporal para arrastrarlo a FL.
    juce::File midiTemporal(int opcion) const;

private:
    void aplicarEstado(const AjustesPlugin& a, Resultado r);
    void terminarBusqueda(Resultado r, const Peticion& p);
    void cambiarResultado(Resultado r);
    void guardarEnHistorial(const Peticion& p, const Resultado& r);
    static juce::File archivoHistorial();

    Reglas reglas_;
    Historial historial_;
    Resultado resultado_;
    std::vector<Generacion> generaciones_;
    Escucha escucha_;
    std::atomic<double> bpm_{0};

    std::thread hilo_;
    std::atomic<bool> buscando_{false}, parar_{false};
    std::atomic<double> progreso_{0};
    std::atomic<int> candidatas_{0};

    // Opciones y ajustes se tocan en el hilo de mensajes; FL puede guardar el estado desde otro hilo.
    juce::CriticalSection cerrojo_;
    std::shared_ptr<bool> vivo_ = std::make_shared<bool>(true);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Procesador)
};

}  // namespace pmidi
