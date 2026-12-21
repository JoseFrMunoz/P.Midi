// Ventana del plugin (boceto v2): cabecera con el tempo de FL, barra de filtros, 3 opciones con su mini
// piano roll (se arrastran a FL), desplegable «Ajustes» y ventana de configuración.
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
    enum class Icono { Rueda, Cerrar };
    BotonIcono(Icono i, Aspecto& a) : juce::Button({}), icono_(i), aspecto_(a) {}
    void paintButton(juce::Graphics&, bool encima, bool pulsado) override;

private:
    Icono icono_;
    Aspecto& aspecto_;
};

// Una opción: nombre, carácter, mini piano roll de 8 compases y asa para arrastrar a FL.
class FilaOpcion : public juce::Component, public juce::SettableTooltipClient {
public:
    FilaOpcion(Editor& e, int indice);
    void paint(juce::Graphics&) override;
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;

private:
    juce::Rectangle<int> zonaRoll() const;
    juce::Rectangle<int> zonaAsa() const;
    bool arrastrable(juce::Point<int> p) const;
    Editor& editor_;
    int indice_;
    bool arrastrando_ = false;
};

// Desplegable «Ajustes» (360 × 270).
class PanelAjustes : public juce::Component {
public:
    explicit PanelAjustes(Editor& e);
    void paint(juce::Graphics&) override;
    void resized() override;
    void actualizar();

private:
    Editor& editor_;
    juce::ComboBox desde_, hasta_;
    juce::Slider swing_, humanizar_, variedad_;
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
    void cerrarPaneles();

    static constexpr int kAncho = 820, kAlto = 500;

private:
    Editor& editor_;
    juce::ComboBox estilo_, tonalidad_, escala_;
    juce::TextButton ajustes_, generar_;
    BotonIcono config_;
    std::array<std::unique_ptr<FilaOpcion>, kOpciones> filas_;
    std::unique_ptr<Velo> velo_;
    std::unique_ptr<PanelAjustes> panelAjustes_;
    std::unique_ptr<PanelConfiguracion> panelConfig_;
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

private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    std::unique_ptr<juce::PropertiesFile> preferencias_;
    juce::ComponentBoundsConstrainer limites_;
    juce::TooltipWindow avisos_{this, 600};
    Contenido contenido_;
    double escala_ = 1.0, bpmMostrado_ = -1;
};

}  // namespace pmidi
