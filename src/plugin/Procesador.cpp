#include "Procesador.h"

#include "Traza.h"

#include "BinaryData.h"
#include "Editor.h"
#include "midi.h"
#include "nlohmann/json.hpp"
#include "serializacion.h"
#include "teoria.h"

namespace pmidi {

namespace {

using json = nlohmann::json;

juce::String sinRaros(juce::String s) {
    return s.replaceCharacters("/\\:*?\"<>|", "---------").trim();
}

}  // namespace

Procesador::Procesador()
    : juce::AudioProcessor(BusesProperties().withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      reglas_(Reglas::cargarTexto(std::string(BinaryData::pmidi_reglas_json, BinaryData::pmidi_reglas_jsonSize))) {
    trazaIniciar();
    PMIDI_TRAZA("Procesador creado");
}

bool Procesador::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto& s = l.getMainOutputChannelSet();
    return s == juce::AudioChannelSet::stereo() || s == juce::AudioChannelSet::mono();
}

void Procesador::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals sinDenormales;
    audio.clear();
    midi.clear();
    if (auto* ph = getPlayHead())
        if (const auto pos = ph->getPosition())
            if (const auto bpm = pos->getBpm()) bpm_.store(*bpm);
}

Procesador::~Procesador() {
    PMIDI_TRAZA("~Procesador");
    *vivo_ = false;
}

juce::AudioProcessorEditor* Procesador::createEditor() {
    PMIDI_TRAZA("createEditor");
    return new Editor(*this);
}

void Procesador::generar() {
    PMIDI_AMBITO("generar");
    Peticion p;
    p.estilo = ajustes.estilo;
    p.tonica = ajustes.tonica;
    p.bpm = bpmParaMidi();
    p.nota_min = ajustes.nota_min;
    p.nota_max = ajustes.nota_max;
    p.swing = ajustes.swing;
    p.humanizar = ajustes.humanizar;
    p.variedad = ajustes.variedad;
    p.semilla = static_cast<uint64_t>(juce::Random::getSystemRandom().nextInt64()) ^
                static_cast<uint64_t>(juce::Time::getHighResolutionTicks());
    auto r = Generador(reglas_).generar(p, &historial_);
    {
        const juce::ScopedLock l(cerrojo_);
        resultado_ = std::move(r);
    }
    sendChangeMessage();
}

void Procesador::aplicarEstado(const AjustesPlugin& a, Resultado r) {
    PMIDI_AMBITO("aplicarEstado");
    {
        const juce::ScopedLock l(cerrojo_);
        ajustes = a;
        resultado_ = std::move(r);
    }
    for (const auto& o : resultado_.opciones) historial_.anadir(o.huella);
    sendChangeMessage();
}

juce::File Procesador::midiTemporal(int opcion) const {
    if (opcion < 0 || opcion >= static_cast<int>(resultado_.opciones.size())) return {};
    const auto& o = resultado_.opciones[static_cast<size_t>(opcion)];
    const auto carpeta = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("P.Midi");
    carpeta.createDirectory();
    const auto& estilo = reglas_.estilo(o.estilo);
    const auto nombre = sinRaros(juce::String::fromUTF8(("P.Midi " + estilo.nombre + " " + nombreNota(o.tonica) +
                                                         " menor " + std::to_string(opcion + 1)).c_str()));
    const auto archivo = carpeta.getChildFile(nombre + ".mid");
    // El tempo del MIDI es el de FL en este momento (por si cambió desde que se generó).
    if (!escribirMidi(archivo.getFullPathName().toStdString(), o, bpmParaMidi(),
                      "P.Midi " + o.estilo + " " + std::to_string(opcion + 1)))
        return {};
    return archivo;
}

void Procesador::getStateInformation(juce::MemoryBlock& destino) {
    PMIDI_AMBITO("getState");
    const juce::ScopedLock l(cerrojo_);
    json ops = json::array();
    for (const auto& o : resultado_.opciones) ops.push_back(opcionAJson(o));
    const json j = {{"version", 1},
                    {"estilo", ajustes.estilo},
                    {"tonica", ajustes.tonica},
                    {"nota_min", ajustes.nota_min},
                    {"nota_max", ajustes.nota_max},
                    {"swing", ajustes.swing},
                    {"humanizar", ajustes.humanizar},
                    {"variedad", ajustes.variedad},
                    {"opciones", ops}};
    const auto texto = j.dump();
    destino.replaceAll(texto.data(), texto.size());
}

void Procesador::setStateInformation(const void* datos, int tam) {
    PMIDI_AMBITO("setState");
    try {
        const auto j = json::parse(std::string(static_cast<const char*>(datos), static_cast<size_t>(tam)));
        AjustesPlugin a;
        a.estilo = j.value("estilo", a.estilo);
        if (!reglas_.estilos.count(a.estilo)) a.estilo = "trap";
        a.tonica = std::clamp(j.value("tonica", a.tonica), 0, 11);
        a.nota_min = j.value("nota_min", a.nota_min);
        a.nota_max = j.value("nota_max", a.nota_max);
        a.swing = j.value("swing", a.swing);
        a.humanizar = j.value("humanizar", a.humanizar);
        a.variedad = j.value("variedad", a.variedad);
        Resultado r;
        for (const auto& o : j.value("opciones", json::array())) r.opciones.push_back(opcionDeJson(o));
        if (juce::MessageManager::getInstance()->isThisTheMessageThread()) {
            aplicarEstado(a, std::move(r));
        } else {  // la ventana lee las opciones en el hilo de mensajes: se aplica allí
            std::weak_ptr<bool> vivo = vivo_;
            auto compartido = std::make_shared<Resultado>(std::move(r));
            juce::MessageManager::callAsync([this, vivo, a, compartido] {
                if (const auto v = vivo.lock(); v && *v) aplicarEstado(a, std::move(*compartido));
            });
        }
    } catch (const std::exception&) {
        // Estado dañado o de otra versión: se empieza de cero.
    }
}

}  // namespace pmidi

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new pmidi::Procesador(); }
