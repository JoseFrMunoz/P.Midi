// Aspecto de la ventana: paletas del boceto v2, fuentes incrustadas y controles dibujados a medida.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace pmidi {

inline juce::String tx(const char* utf8) { return juce::String::fromUTF8(utf8); }

struct Paleta {
    juce::String id, nombre;
    juce::Colour fondo, barra, control, borde, borde2, texto, texto2, acento, botonFondo, botonTexto;
};

// Pizarra (por defecto), Carbón, Sepia y Niebla (clara). Valores del boceto; los que el boceto no da
// (barra, bordes y texto de Carbón, Sepia y Niebla) salen de los suyos. [REVISAR]
const std::array<Paleta, 4>& paletas();
const Paleta& paleta(const juce::String& id);

enum class Fuente { Normal, Media, Seminegrita, Titulo, Numeros };

class Aspecto : public juce::LookAndFeel_V4 {
public:
    Aspecto();
    void ponerPaleta(const Paleta& p);
    const Paleta& p() const { return *paleta_; }

    juce::Font fuente(Fuente f, float alto) const;

    // ---------------------------------------------------------------- LookAndFeel
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font& f) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return fuente(Fuente::Normal, 13.5f); }
    juce::Font getPopupMenuFont() override { return fuente(Fuente::Normal, 13.5f); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return fuente(Fuente::Media, 13.5f); }
    juce::Font getLabelFont(juce::Label& l) override { return l.getFont(); }
    void drawComboBox(juce::Graphics&, int w, int h, bool abajo, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground(juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>&, bool separador, bool activo, bool resaltado,
                           bool marcado, bool submenu, const juce::String& texto, const juce::String& atajo,
                           const juce::Drawable* icono, const juce::Colour* color) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool encima, bool pulsado) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool encima, bool pulsado) override;
    void drawLinearSlider(juce::Graphics&, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle, juce::Slider&) override;
    void drawTooltip(juce::Graphics&, const juce::String& texto, int w, int h) override;
    void drawCornerResizer(juce::Graphics&, int w, int h, bool encima, bool arrastrando) override;

private:
    const Paleta* paleta_ = nullptr;
    juce::Typeface::Ptr normal_, media_, semi_, titulo_, numeros_;
};

}  // namespace pmidi
