// pmidi-captura: dibuja la ventana del plugin en PNG sin FL (para revisar la interfaz).
// Uso: pmidi-captura <carpeta>  → main_<paleta>.png, buscando.png, desplegado.png, candados.png, escucha.png,
//      historial.png, ajustes.png, configuracion.png, main_75.png, main_150.png
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "../../src/plugin/Editor.h"
#include "../../src/plugin/Procesador.h"

namespace {

void guardar(juce::Component& c, const juce::File& f) {
    const auto img = c.createComponentSnapshot(c.getLocalBounds(), true, 2.0f);
    f.deleteFile();
    juce::FileOutputStream s(f);
    juce::PNGImageFormat().writeImageToStream(img, s);
    std::cout << f.getFullPathName() << "\n";
}

}  // namespace

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir(argc > 1 ? juce::String(argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    dir.createDirectory();
    pmidi::Procesador proc;
    proc.ajustes.estilo = "trap";
    proc.ajustes.tonica = 9;
    std::unique_ptr<pmidi::Editor> ed(static_cast<pmidi::Editor*>(proc.createEditor()));
    ed->ponerEscala(1.0);
    auto esperar = [&](double ms) {
        juce::MessageManager::getInstance()->runDispatchLoopUntil(static_cast<int>(ms));
    };
    // El editor lanza la búsqueda al abrirse: captura a mitad y espera a que acabe.
    esperar(900);
    guardar(*ed, dir.getChildFile("buscando.png"));
    for (int i = 0; i < 60 && proc.buscando(); ++i) esperar(100);
    esperar(200);
    std::cout << "opciones: " << proc.numOpciones() << ", candidatas: " << proc.candidatasBusqueda() << ", puntuaciones:";
    for (int i = 0; i < proc.numOpciones(); ++i) std::cout << " " << juce::roundToInt(proc.opcion(i)->puntuacion);
    std::cout << "\n";
    for (const auto& p : pmidi::paletas()) {
        ed->ponerPaleta(p.id);
        guardar(*ed, dir.getChildFile("main_" + p.id + ".png"));
    }
    ed->ponerPaleta("pizarra");
    auto* contenido = dynamic_cast<pmidi::Contenido*>(ed->getChildComponent(0));
    contenido->desplegar(true);
    esperar(50);
    guardar(*ed, dir.getChildFile("desplegado.png"));
    contenido->desplegar(false);
    proc.alternarCandado(0, 0);
    proc.alternarCandado(0, 1);
    proc.alternarCandado(0, 2);
    proc.alternarCandado(0, 3);
    esperar(50);
    guardar(*ed, dir.getChildFile("candados.png"));
    // Candados: generar otra vez y comprobar que los compases 1–4 de la opción 1 no cambian.
    std::vector<pmidi::Nota> antes;
    for (const auto& n : proc.opcion(0)->notas)
        if (n.inicio < 4 * pmidi::kCompas) antes.push_back(n);
    proc.generar();
    for (int i = 0; i < 60 && proc.buscando(); ++i) esperar(100);
    esperar(100);
    std::vector<pmidi::Nota> despues;
    for (const auto& n : proc.opcion(0)->notas)
        if (n.inicio < 4 * pmidi::kCompas) despues.push_back(n);
    bool iguales = antes.size() == despues.size();
    for (size_t i = 0; iguales && i < antes.size(); ++i)
        iguales = antes[i].altura == despues[i].altura && antes[i].inicio == despues[i].inicio;
    std::cout << "candados respetados: " << iguales << " (" << antes.size() << " notas), bloqueados " << proc.opcion(0)->bloqueados << "\n";
    proc.quitarCandados(0);
    // Escucha: suena la opción 2; se procesan unos bloques de audio.
    proc.prepareToPlay(48000, 512);
    proc.escuchar(1);
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    float pico = 0;
    for (int b = 0; b < 200; ++b) {
        proc.processBlock(audio, midi);
        pico = std::max(pico, audio.getMagnitude(0, 512));
    }
    std::cout << "escucha sierra: pico " << pico << ", posición " << proc.posicionEscucha() << "\n";
    esperar(100);
    guardar(*ed, dir.getChildFile("escucha.png"));
    proc.ajustes.sonido = pmidi::Sonido::Piano;
    proc.escuchar(1);  // la para
    proc.escuchar(1);  // suena con piano
    pico = 0;
    for (int b = 0; b < 200; ++b) {
        proc.processBlock(audio, midi);
        pico = std::max(pico, audio.getMagnitude(0, 512));
    }
    std::cout << "escucha piano: pico " << pico << "\n";
    proc.pararEscucha();
    proc.ajustes.sonido = pmidi::Sonido::Sierra;
    contenido->abrirHistorial();
    guardar(*ed, dir.getChildFile("historial.png"));
    contenido->abrirAjustes();
    guardar(*ed, dir.getChildFile("ajustes.png"));
    contenido->abrirConfiguracion();
    guardar(*ed, dir.getChildFile("configuracion.png"));
    contenido->cerrarPaneles();
    ed->ponerEscala(0.75);
    guardar(*ed, dir.getChildFile("main_75.png"));
    ed->ponerEscala(1.5);
    guardar(*ed, dir.getChildFile("main_150.png"));
    ed->ponerEscala(1.0);
    // Arrastre: el .mid temporal existe y tiene el tempo.
    const auto f = proc.midiTemporal(0);
    std::cout << "midi temporal: " << f.getFullPathName() << " (" << f.getSize() << " bytes)\n";
    // Guardar y recuperar el estado.
    juce::MemoryBlock estado;
    proc.getStateInformation(estado);
    pmidi::Procesador otro;
    otro.setStateInformation(estado.getData(), static_cast<int>(estado.getSize()));
    std::cout << "estado: " << estado.getSize() << " bytes, opciones recuperadas: " << otro.resultado().opciones.size()
              << ", estilo " << otro.ajustes.estilo << ", iguales: "
              << (otro.resultado().opciones.size() == proc.resultado().opciones.size() &&
                  otro.resultado().opciones[1].notas.size() == proc.resultado().opciones[1].notas.size())
              << "\n";
    ed.reset();
    return 0;
}
