// Ventana del plugin (boceto v2 + parte 4): cabecera con el tempo de FL, barra de filtros, las 3 mejores opciones
// con su mini piano roll (se escuchan, se bloquean por compases y se arrastran a FL), desplegable con las 7
// siguientes, «Ajustes», historial y configuración.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <array>
#include <memory>

#include "Aspecto.h"
#include "Procesador.h"

namespace pmidi {

class Editor;

// Botón con un icono dibujado (rueda dentada, asa de arrastre...).
class BotonIcono : public juce::Button {
public:
    enum class Icono { Rueda, Cerrar, Reloj };
    BotonIcono(Icono i, Aspecto& a) : juce::Button({}), icono_(i), aspecto_(a) {}
    void paintButton(juce::Graphics&, bool encima, bool pulsado) override;

private:
    Icono icono_;
    Aspecto& aspecto_;
};

// Una opción: nombre, carácter, puntuación, mini piano roll de 8 compases (los números de compás son candados),
// botón de escucha y asa para arrastrar a FL.
class FilaOpcion : public juce::Component, public juce::TooltipClient {
public:
    FilaOpcion(Editor& e, int indice);
    void paint(juce::Graphics&) override;
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override {
        encima_ = Zona::Nada;
        repaint();
    }
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    juce::String getTooltip() override;

private:
    enum class Zona { Nada, Roll, Asa, Play, Candado };
    Zona zonaEn(juce::Point<int> p, int* compas = nullptr) const;
    juce::Rectangle<int> zonaRoll() const;
    juce::Rectangle<int> zonaAsa() const;
    juce::Rectangle<int> zonaPlay() const;
    juce::Rectangle<int> celda(int compas) const;
    const Opcion* opcion() const;
    Editor& editor_;
    int indice_;
    bool arrastrando_ = false;
    Zona encima_ = Zona::Nada;
};

// Las 10 opciones, una debajo de otra (dentro de un Viewport: se ven 3; con el desplegable, las 10).
class ListaOpciones : public juce::Component {
public:
    explicit ListaOpciones(Editor& e);
    void resized() override;
    void ponerVisibles(int n, int altoFila);
    void repintarFilas();

private:
    std::array<std::unique_ptr<FilaOpcion>, kLista> filas_;
    int visibles_ = kOpciones, alto_ = 97;
};

// Flecha del desplegable: «Ver las 7 siguientes» / «Ocultar las 7 siguientes».
class BotonDesplegar : public juce::Button {
public:
    explicit BotonDesplegar(Aspecto& a) : juce::Button({}), aspecto_(a) {}
    void paintButton(juce::Graphics&, bool encima, bool pulsado) override;

private:
    Aspecto& aspecto_;
};

// Desplegable «Ajustes» (360 × 316).
class PanelAjustes : public juce::Component {
public:
    explicit PanelAjustes(Editor& e);
    void paint(juce::Graphics&) override;
    void resized() override;
    void actualizar();

    static constexpr int kAlto = 316;

private:
    Editor& editor_;
    juce::ComboBox desde_, hasta_;
    juce::Slider swing_, humanizar_, variedad_;
    juce::TextButton sierra_, piano_;
};

// Ventana del historial (520 × 380): generaciones guardadas en disco; se recuperan con un clic.
class PanelHistorial : public juce::Component {
public:
    explicit PanelHistorial(Editor& e);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class Lista : public juce::Component {
    public:
        explicit Lista(Editor& e) : editor_(e) {}
        void paint(juce::Graphics&) override;
        void mouseMove(const juce::MouseEvent& e) override;
        void mouseExit(const juce::MouseEvent&) override;
        void mouseUp(const juce::MouseEvent& e) override;
        static constexpr int kFila = 46;

    private:
        int filaEn(int y) const;
        Editor& editor_;
        int encima_ = -1;
    };
    void actualizar();
    Editor& editor_;
    BotonIcono cerrar_;
    juce::Viewport vista_;
    Lista lista_;
    juce::TextButton borrar_, listo_;
    bool confirmar_ = false;
};

// Ventana de configuración (440 × 340): paleta y tamaño.
class PanelConfiguracion : public juce::Component {
public:
    explicit PanelConfiguracion(Editor& e);
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    juce::Rectangle<int> tarjeta(int i) const;
    juce::Rectangle<int> tamano(int i) const;
    Editor& editor_;
    BotonIcono cerrar_;
    juce::TextButton listo_;
};

// Velo detrás de un panel: lo cierra al pulsar fuera.
class Velo : public juce::Component {
public:
    Velo(juce::Colour c, std::function<void()> alPulsar) : color_(c), alPulsar_(std::move(alPulsar)) {}
    void paint(juce::Graphics& g) override { g.fillAll(color_); }
    void mouseDown(const juce::MouseEvent&) override {
        if (alPulsar_) alPulsar_();
    }
    void ponerColor(juce::Colour c) {
        color_ = c;
        repaint();
    }

private:
    juce::Colour color_;
    std::function<void()> alPulsar_;
};

// Todo el contenido a tamaño base (820 × 500); el editor lo escala del 75 al 150 %.
class Contenido : public juce::Component {
public:
    explicit Contenido(Editor& e);
    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    void actualizarFiltros();
    void actualizarOpciones();
    void abrirAjustes();
    void abrirConfiguracion();
    void abrirHistorial();
    void cerrarPaneles();
    void desplegar(bool abierto);
    bool desplegado() const { return desplegado_; }
    void repintarBusqueda();
    void repintarEscucha() { lista_.repintarFilas(); }

    static constexpr int kAncho = 820, kAlto = 500;

private:
    Editor& editor_;
    juce::ComboBox estilo_, tonalidad_, escala_;
    juce::TextButton ajustes_, generar_;
    BotonIcono config_, historial_;
    juce::Viewport vista_;
    ListaOpciones lista_;
    BotonDesplegar desplegar_;
    bool desplegado_ = false;
    std::unique_ptr<Velo> velo_;
    std::unique_ptr<PanelAjustes> panelAjustes_;
    std::unique_ptr<PanelConfiguracion> panelConfig_;
    std::unique_ptr<PanelHistorial> panelHistorial_;
    friend class Editor;
};

class Editor : public juce::AudioProcessorEditor, private juce::ChangeListener, private juce::Timer {
public:
    explicit Editor(Procesador& p);
    ~Editor() override;
    void paint(juce::Graphics& g) override { g.fillAll(aspecto.p().fondo); }
    void resized() override;

    Procesador& proc;
    Aspecto aspecto;

    void generar();
    void ponerPaleta(const juce::String& id);
    void ponerEscala(double escala);
    double escala() const { return escala_; }
    double bpmMostrado() const { return bpmMostrado_; }

    // Nombres para la ventana.
    juce::String caracter(int opcion) const;
    juce::String detalle(int opcion) const;
    void cambiarSonido(Sonido s);
    void contenidoCerrarPaneles();

private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    std::unique_ptr<juce::PropertiesFile> preferencias_;
    juce::ComponentBoundsConstrainer limites_;
    juce::TooltipWindow avisos_{this, 600};
    Contenido contenido_;
    double escala_ = 1.0, bpmMostrado_ = -1;
    bool rapido_ = false;  // temporizador a 30 Hz mientras busca o suena
};

}  // namespace pmidi
