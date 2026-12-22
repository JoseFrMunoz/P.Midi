#include "Procesador.h"

#include "Traza.h"

#include "BinaryData.h"
#include "Editor.h"
#include "midi.h"
#include "nlohmann/json.hpp"
#include "teoria.h"

namespace pmidi {

namespace {

using json = nlohmann::json;

juce::String sinRaros(juce::String s) { return s.replaceCharacters("/\\:*?\"<>|", "---------").trim(); }

std::string ahora() {
    return juce::Time::getCurrentTime().formatted("%Y-%m-%dT%H:%M:%S").toStdString();
}

}  // namespace

Procesador::Procesador()
    : juce::AudioProcessor(BusesProperties().withOutput("Salida", juce::AudioChannelSet::stereo(), true)),
      reglas_(Reglas::cargarTexto(std::string(BinaryData::pmidi_reglas_json, BinaryData::pmidi_reglas_jsonSize))) {
    trazaIniciar();
    PMIDI_TRAZA("Procesador creado");
    // Historial en disco: lo que salió en cualquier proyecto no vuelve a salir.
    generaciones_ = leerHistorial(archivoHistorial().getFullPathName().toStdString());
    for (const auto& g : generaciones_)
        for (const auto& o : g.opciones) historial_.anadir(o.huella);
}

Procesador::~Procesador() {
    PMIDI_TRAZA("~Procesador");
    *vivo_ = false;
    parar_ = true;
    if (hilo_.joinable()) hilo_.join();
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
    escucha_.procesar(audio, bpmParaMidi());
}

juce::AudioProcessorEditor* Procesador::createEditor() {
    PMIDI_TRAZA("createEditor");
    return new Editor(*this);
}

const Opcion* Procesador::opcion(int i) const {
    if (i < 0 || i >= numOpciones()) return nullptr;
    return &resultado_.opciones[static_cast<size_t>(i)];
}

// ------------------------------------------------------------------ búsqueda

void Procesador::generar() {
    PMIDI_AMBITO("generar");
    if (buscando_) return;
    if (hilo_.joinable()) hilo_.join();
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

    Busqueda b;
    b.segundos = kSegundosBusqueda;
    b.anteriores = resultado_.opciones;  // las que tienen candados se rehacen en su puesto
    auto historial = std::make_shared<Historial>(historial_);  // copia: el hilo no toca la del procesador
    buscando_ = true;
    parar_ = false;
    progreso_ = 0;
    candidatas_ = 0;
    sendChangeMessage();

    std::weak_ptr<bool> vivo = vivo_;
    hilo_ = std::thread([this, vivo, p, b, historial]() mutable {
        b.progreso = [this](double f, int n) {
            progreso_ = f;
            candidatas_ = n;
            return !parar_.load();
        };
        Resultado r;
        try {
            r = Generador(reglas_).buscar(p, b, historial.get());
        } catch (const std::exception& e) {
            r.aviso = std::string("no se pudo generar: ") + e.what();
        }
        auto compartido = std::make_shared<Resultado>(std::move(r));
        juce::MessageManager::callAsync([this, vivo, compartido, p] {
            if (const auto v = vivo.lock(); v && *v) terminarBusqueda(std::move(*compartido), p);
        });
    });
}

void Procesador::terminarBusqueda(Resultado r, const Peticion& p) {
    PMIDI_AMBITO("terminarBusqueda");
    buscando_ = false;
    progreso_ = 1;
    if (r.cancelada || r.opciones.empty()) {
        if (!r.aviso.empty()) {
            const juce::ScopedLock l(cerrojo_);
            resultado_.aviso = r.aviso;
        }
        sendChangeMessage();
        return;
    }
    for (const auto& o : r.opciones) historial_.anadir(o.huella);
    guardarEnHistorial(p, r);
    escucha_.parar();
    cambiarResultado(std::move(r));
}

void Procesador::cambiarResultado(Resultado r) {
    {
        const juce::ScopedLock l(cerrojo_);
        resultado_ = std::move(r);
    }
    sendChangeMessage();
}

// ------------------------------------------------------------------ candados

void Procesador::alternarCandado(int i, int compas) {
    if (!opcion(i) || compas < 0 || compas >= kCompases || buscando_) return;
    {
        const juce::ScopedLock l(cerrojo_);
        resultado_.opciones[static_cast<size_t>(i)].bloqueados ^= 1 << compas;
    }
    sendChangeMessage();
}

void Procesador::quitarCandados(int i) {
    if (!opcion(i) || buscando_) return;
    {
        const juce::ScopedLock l(cerrojo_);
        resultado_.opciones[static_cast<size_t>(i)].bloqueados = 0;
    }
    sendChangeMessage();
}

// ------------------------------------------------------------------ preescucha

void Procesador::escuchar(int i) {
    if (escucha_.sonando() == i) {
        escucha_.parar();
    } else if (const auto* o = opcion(i)) {
        escucha_.tocar(i, o->notas, ajustes.sonido);
    }
    sendChangeMessage();
}

// ------------------------------------------------------------------ historial en disco

juce::File Procesador::archivoHistorial() {
    const auto carpeta = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("P.Midi");
    carpeta.createDirectory();
    return carpeta.getChildFile("historial.jsonl");
}

void Procesador::guardarEnHistorial(const Peticion& p, const Resultado& r) {
    Generacion g;
    g.fecha = ahora();
    g.estilo = p.estilo;
    g.tonica = p.tonica;
    g.bpm = p.bpm;
    g.opciones = r.opciones;
    // Otra instancia del plugin puede haber escrito mientras tanto: se relee, se añade y se escribe.
    juce::InterProcessLock cerrojoArchivo("P.Midi.historial");
    const juce::InterProcessLock::ScopedLockType l(cerrojoArchivo);
    const auto ruta = archivoHistorial().getFullPathName().toStdString();
    auto todas = leerHistorial(ruta);
    todas.push_back(g);
    if (todas.size() > kMaxHistorial) todas.erase(todas.begin(), todas.end() - static_cast<long>(kMaxHistorial));
    escribirHistorial(ruta, todas, kMaxHistorial);
    generaciones_ = std::move(todas);
    for (const auto& x : generaciones_)
        for (const auto& o : x.opciones) historial_.anadir(o.huella);
}

void Procesador::recuperar(size_t i) {
    if (i >= generaciones_.size() || buscando_) return;
    const auto& g = generaciones_[i];
    if (!reglas_.estilos.count(g.estilo)) return;
    escucha_.parar();
    ajustes.estilo = g.estilo;
    ajustes.tonica = g.tonica;
    Resultado r;
    r.opciones = g.opciones;
    cambiarResultado(std::move(r));
}

void Procesador::borrarHistorial() {
    juce::InterProcessLock cerrojoArchivo("P.Midi.historial");
    const juce::InterProcessLock::ScopedLockType l(cerrojoArchivo);
    archivoHistorial().deleteFile();
    generaciones_.clear();
    historial_.borrar();
    for (const auto& o : resultado_.opciones) historial_.anadir(o.huella);  // las de la vista siguen contando
    sendChangeMessage();
}

// ------------------------------------------------------------------ arrastre

juce::File Procesador::midiTemporal(int i) const {
    const auto* o = opcion(i);
    if (!o) return {};
    const auto carpeta = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("P.Midi");
    carpeta.createDirectory();
    const auto& estilo = reglas_.estilo(o->estilo);
    const auto nombre = sinRaros(juce::String::fromUTF8(("P.Midi " + estilo.nombre + " " + nombreNota(o->tonica) +
                                                         " menor " + std::to_string(i + 1)).c_str()));
    const auto archivo = carpeta.getChildFile(nombre + ".mid");
    // El tempo del MIDI es el de FL en este momento (por si cambió desde que se generó).
    if (!escribirMidi(archivo.getFullPathName().toStdString(), *o, bpmParaMidi(),
                      "P.Midi " + o->estilo + " " + std::to_string(i + 1)))
        return {};
    return archivo;
}

// ------------------------------------------------------------------ estado del proyecto

void Procesador::getStateInformation(juce::MemoryBlock& destino) {
    PMIDI_AMBITO("getState");
    const juce::ScopedLock l(cerrojo_);
    json ops = json::array();
    for (const auto& o : resultado_.opciones) ops.push_back(opcionAJson(o));
    const json j = {{"version", 2},
                    {"estilo", ajustes.estilo},
                    {"tonica", ajustes.tonica},
                    {"nota_min", ajustes.nota_min},
                    {"nota_max", ajustes.nota_max},
                    {"swing", ajustes.swing},
                    {"humanizar", ajustes.humanizar},
                    {"variedad", ajustes.variedad},
                    {"sonido", ajustes.sonido == Sonido::Piano ? "piano" : "sierra"},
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
        a.sonido = j.value("sonido", std::string("sierra")) == "piano" ? Sonido::Piano : Sonido::Sierra;
        Resultado r;
        for (const auto& o : j.value("opciones", json::array())) {
            auto x = opcionDeJson(o);
            if (reglas_.estilos.count(x.estilo)) r.opciones.push_back(std::move(x));
            if (r.opciones.size() >= static_cast<size_t>(kLista)) break;
        }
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

void Procesador::aplicarEstado(const AjustesPlugin& a, Resultado r) {
    PMIDI_AMBITO("aplicarEstado");
    escucha_.parar();
    {
        const juce::ScopedLock l(cerrojo_);
        ajustes = a;
        resultado_ = std::move(r);
    }
    for (const auto& o : resultado_.opciones) historial_.anadir(o.huella);
    sendChangeMessage();
}

}  // namespace pmidi

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new pmidi::Procesador(); }
