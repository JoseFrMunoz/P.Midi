// Procesador del plugin: genera las opciones con el motor, lee el tempo de FL y guarda los ajustes
// con el proyecto. No produce sonido (la preescucha llega en la parte 4).
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

#include "generador.h"
#include "historial.h"
#include "reglas.h"

namespace pmidi {

// Ajustes que elige P.P. en la ventana. Se guardan con el proyecto de FL.
struct AjustesPlugin {
    std::string estilo = "trap";
    int tonica = 9;           // La [REVISAR: tonalidad por defecto]
    int nota_min = 48, nota_max = 84;
    double swing = 0, humanizar = 0, variedad = 50;
};

class Procesador : public juce::AudioProcessor, public juce::ChangeBroadcaster {
public:
    Procesador();
    ~Procesador() override { *vivo_ = false; }

    // ---------------------------------------------------------------- AudioProcessor
    void prepareToPlay(double, int) override {}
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
    void generar();

    // Tempo leído de FL; 0 si el anfitrión no lo da (versión independiente).
    double bpmAnfitrion() const { return bpm_.load(); }
    double bpmParaMidi() const { return bpmAnfitrion() > 0 ? bpmAnfitrion() : 140.0; }

    // Escribe la opción en un .mid temporal para arrastrarlo a FL.
    juce::File midiTemporal(int opcion) const;

private:
    Reglas reglas_;
    Historial historial_;
    Resultado resultado_;
    std::atomic<double> bpm_{0};
    // Opciones y ajustes se tocan en el hilo de mensajes; FL puede guardar el estado desde otro hilo.
    juce::CriticalSection cerrojo_;
    std::shared_ptr<bool> vivo_ = std::make_shared<bool>(true);
    void aplicarEstado(const AjustesPlugin& a, Resultado r);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Procesador)
};

}  // namespace pmidi
