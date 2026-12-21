// pmidi-captura: dibuja la ventana del plugin en PNG sin FL (para revisar la interfaz).
// Uso: pmidi-captura <carpeta>  → main_<paleta>.png, ajustes.png, configuracion.png, main_75.png, main_150.png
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
    for (const auto& p : pmidi::paletas()) {
        ed->ponerPaleta(p.id);
        guardar(*ed, dir.getChildFile("main_" + p.id + ".png"));
    }
    ed->ponerPaleta("pizarra");
    auto* contenido = dynamic_cast<pmidi::Contenido*>(ed->getChildComponent(0));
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
              << (otro.resultado().opciones.size() == 3 &&
                  otro.resultado().opciones[1].notas.size() == proc.resultado().opciones[1].notas.size())
              << "\n";
    ed.reset();
    return 0;
}
