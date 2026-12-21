#include "Aspecto.h"

#include "BinaryData.h"

namespace pmidi {

namespace {

juce::Colour c(uint32_t rgb) { return juce::Colour(0xFF000000u | rgb); }

juce::Typeface::Ptr cargar(const char* datos, int tam) {
    return juce::Typeface::createSystemTypefaceFor(datos, static_cast<size_t>(tam));
}

}  // namespace

const std::array<Paleta, 4>& paletas() {
    static const std::array<Paleta, 4> p = {{
        {"pizarra", tx("Pizarra"), c(0x0C0D10), c(0x111317), c(0x1A1D22), c(0x262A31), c(0x323741), c(0xE3E5E8),
         c(0x8D939C), c(0xB4BDC8), c(0xD9DDE2), c(0x0C0D10)},
        {"carbon", tx("Carbón"), c(0x0A0A0A), c(0x121212), c(0x1C1C1C), c(0x272727), c(0x333333), c(0xE6E6E6),
         c(0x8F8F8F), c(0xD4D4D4), c(0xE0E0E0), c(0x0A0A0A)},
        {"sepia", tx("Sepia"), c(0x100E0C), c(0x171411), c(0x201C18), c(0x2D2722), c(0x3A332C), c(0xEAE2D6),
         c(0x978C80), c(0xC9BBA8), c(0xE4D9CA), c(0x100E0C)},
        {"niebla", tx("Niebla (clara)"), c(0xE8E9EB), c(0xF2F3F4), c(0xFFFFFF), c(0xD6D9DD), c(0xC9CCD1), c(0x1E2126),
         c(0x5C626B), c(0x2A2E35), c(0x2A2E35), c(0xF2F3F4)},
    }};
    return p;
}

const Paleta& paleta(const juce::String& id) {
    for (const auto& x : paletas())
        if (x.id == id) return x;
    return paletas()[0];
}

Aspecto::Aspecto() {
    normal_ = cargar(BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);
    media_ = cargar(BinaryData::InterMedium_ttf, BinaryData::InterMedium_ttfSize);
    semi_ = cargar(BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize);
    titulo_ = cargar(BinaryData::SpaceGroteskBold_ttf, BinaryData::SpaceGroteskBold_ttfSize);
    numeros_ = cargar(BinaryData::JetBrainsMonoMedium_ttf, BinaryData::JetBrainsMonoMedium_ttfSize);
    ponerPaleta(paletas()[0]);
}

juce::Font Aspecto::fuente(Fuente f, float alto) const {
    juce::Typeface::Ptr t = normal_;
    switch (f) {
        case Fuente::Media: t = media_; break;
        case Fuente::Seminegrita: t = semi_; break;
        case Fuente::Titulo: t = titulo_; break;
        case Fuente::Numeros: t = numeros_; break;
        case Fuente::Normal: break;
    }
    return juce::Font(juce::FontOptions(t).withHeight(alto));
}

juce::Typeface::Ptr Aspecto::getTypefaceForFont(const juce::Font& f) {
    // Cualquier texto sin fuente propia (ventanas emergentes, avisos) sale en Inter.
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName()) return normal_;
    return juce::LookAndFeel_V4::getTypefaceForFont(f);
}

void Aspecto::ponerPaleta(const Paleta& p) {
    paleta_ = &p;
    setColour(juce::ResizableWindow::backgroundColourId, p.fondo);
    setColour(juce::Label::textColourId, p.texto);
    setColour(juce::ComboBox::textColourId, p.texto);
    setColour(juce::ComboBox::backgroundColourId, p.control);
    setColour(juce::ComboBox::outlineColourId, p.borde2);
    setColour(juce::ComboBox::arrowColourId, p.texto);
    setColour(juce::PopupMenu::backgroundColourId, p.control);
    setColour(juce::PopupMenu::textColourId, p.texto);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, p.borde2);
    setColour(juce::PopupMenu::highlightedTextColourId, p.texto);
    setColour(juce::TextButton::textColourOffId, p.texto);
    setColour(juce::TextButton::textColourOnId, p.texto);
    setColour(juce::TextButton::buttonColourId, p.control);
    setColour(juce::Slider::thumbColourId, p.acento);
    setColour(juce::Slider::trackColourId, p.acento);
    setColour(juce::Slider::backgroundColourId, p.borde2);
    setColour(juce::TooltipWindow::backgroundColourId, p.control);
    setColour(juce::TooltipWindow::textColourId, p.texto);
    setColour(juce::TooltipWindow::outlineColourId, p.borde2);
}

void Aspecto::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) {
    const auto r = juce::Rectangle<float>(0, 0, static_cast<float>(w), static_cast<float>(h)).reduced(0.5f);
    const bool activo = box.isEnabled();
    g.setColour(p().control.withMultipliedAlpha(activo ? 1.0f : 0.6f));
    g.fillRoundedRectangle(r, 6);
    g.setColour(box.isMouseOver(true) && activo ? p().texto2 : p().borde2);
    g.drawRoundedRectangle(r, 6, 1);
    if (!activo) return;
    juce::Path flecha;
    const float cx = w - 15.0f, cy = h * 0.5f;
    flecha.startNewSubPath(cx - 4, cy - 2);
    flecha.lineTo(cx, cy + 2);
    flecha.lineTo(cx + 4, cy - 2);
    g.setColour(p().texto);
    g.strokePath(flecha, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void Aspecto::positionComboBoxText(juce::ComboBox& box, juce::Label& l) {
    l.setBounds(4, 1, box.getWidth() - (box.isEnabled() ? 28 : 8), box.getHeight() - 2);
    l.setFont(getComboBoxFont(box));
    l.setColour(juce::Label::textColourId, box.isEnabled() ? p().texto : p().texto2);
}

void Aspecto::drawPopupMenuBackground(juce::Graphics& g, int w, int h) {
    g.fillAll(p().control);
    g.setColour(p().borde2);
    g.drawRect(0, 0, w, h);
}

void Aspecto::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool separador, bool activo,
                                bool resaltado, bool marcado, bool, const juce::String& texto, const juce::String&,
                                const juce::Drawable*, const juce::Colour*) {
    if (separador) {
        g.setColour(p().borde2);
        g.fillRect(area.reduced(6, 0).withHeight(1).withY(area.getCentreY()));
        return;
    }
    auto r = area.reduced(4, 1);
    if (resaltado && activo) {
        g.setColour(p().borde2);
        g.fillRoundedRectangle(r.toFloat(), 4);
    }
    g.setColour(activo ? p().texto : p().texto2);
    g.setFont(marcado ? fuente(Fuente::Seminegrita, 13.5f) : fuente(Fuente::Normal, 13.5f));
    g.drawFittedText(texto, r.reduced(8, 0), juce::Justification::centredLeft, 1);
    if (marcado) {
        g.setColour(p().acento);
        g.fillEllipse(static_cast<float>(r.getRight() - 14), r.getCentreY() - 3.0f, 6, 6);
    }
}

void Aspecto::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool encima, bool pulsado) {
    const auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    const bool principal = b.getProperties().getWithDefault("principal", false);
    const bool plano = b.getProperties().getWithDefault("plano", false);
    if (plano) {
        if (encima || pulsado) {
            g.setColour(p().control);
            g.fillRoundedRectangle(r, 6);
        }
        return;
    }
    if (principal) {
        g.setColour(p().botonFondo.brighter(encima ? 0.06f : 0.0f).darker(pulsado ? 0.12f : 0.0f));
        g.fillRoundedRectangle(r, 6);
        return;
    }
    const bool marcado = b.getToggleState();
    g.setColour(marcado ? p().borde : p().control.brighter(encima ? 0.05f : 0.0f));
    g.fillRoundedRectangle(r, 6);
    g.setColour(marcado || encima ? p().texto2 : p().borde2);
    g.drawRoundedRectangle(r, 6, 1);
}

void Aspecto::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool) {
    const bool principal = b.getProperties().getWithDefault("principal", false);
    g.setFont(principal ? fuente(Fuente::Titulo, 14.5f) : getTextButtonFont(b, b.getHeight()));
    g.setColour(principal ? p().botonTexto : p().texto);
    // El botón principal deja sitio a su icono a la izquierda; «Ajustes», a su flecha a la derecha.
    auto zona = b.getLocalBounds().reduced(8, 0);
    if (principal) zona = zona.withTrimmedLeft(18);
    else if (b.getProperties().getWithDefault("flecha", false)) zona = zona.withTrimmedRight(16);
    g.drawFittedText(b.getButtonText(), zona, juce::Justification::centred, 1);
}

void Aspecto::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                               juce::Slider::SliderStyle, juce::Slider&) {
    const float cy = y + h * 0.5f;
    const auto pista = juce::Rectangle<float>(static_cast<float>(x), cy - 3, static_cast<float>(w), 6);
    g.setColour(p().borde);
    g.fillRoundedRectangle(pista, 3);
    g.setColour(p().borde2);
    g.drawRoundedRectangle(pista, 3, 1);
    g.setColour(p().acento.withAlpha(0.35f));
    g.fillRoundedRectangle(pista.withRight(pos), 3);
    g.setColour(p().acento);
    g.fillEllipse(pos - 8, cy - 8, 16, 16);
}

void Aspecto::drawTooltip(juce::Graphics& g, const juce::String& texto, int w, int h) {
    g.fillAll(p().control);
    g.setColour(p().borde2);
    g.drawRect(0, 0, w, h);
    g.setColour(p().texto);
    g.setFont(fuente(Fuente::Normal, 12.5f));
    g.drawFittedText(texto, 8, 0, w - 16, h, juce::Justification::centredLeft, 3);
}

void Aspecto::drawCornerResizer(juce::Graphics& g, int w, int h, bool encima, bool) {
    g.setColour((encima ? p().texto : p().texto2).withAlpha(0.7f));
    for (int i = 0; i < 3; ++i) {
        const float d = 4.0f + 4.0f * i;
        g.drawLine(w - d, static_cast<float>(h - 2), static_cast<float>(w - 2), h - d, 1.2f);
    }
}

}  // namespace pmidi
