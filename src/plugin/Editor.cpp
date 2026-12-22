#include "Editor.h"

#include "Traza.h"

#include "informe.h"
#include "teoria.h"

namespace pmidi {

namespace {

const char* const kNotasFL[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
// Rango de octavas en notación de FL (C5 = Do central = MIDI 60).
const std::array<int, 4> kDesde = {36, 48, 60, 72};  // C3–C6
const std::array<int, 4> kHasta = {60, 72, 84, 96};  // C5–C8
const std::array<double, 4> kTamanos = {0.75, 1.0, 1.25, 1.5};

juce::String notaFL(int midi) { return juce::String(kNotasFL[midi % 12]) + juce::String(midi / 12); }

juce::String utf8(const std::string& s) { return juce::String::fromUTF8(s.c_str()); }

void textoEn(juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, juce::Justification j) {
    g.drawFittedText(t, r, j, 1, 1.0f);
}

}  // namespace

// ==================================================================== BotonIcono

void BotonIcono::paintButton(juce::Graphics& g, bool encima, bool pulsado) {
    PMIDI_AMBITO("BotonIcono::paint");
    const auto& p = aspecto_.p();
    auto r = getLocalBounds().toFloat();
    if (encima || pulsado) {
        g.setColour(p.control);
        g.fillRoundedRectangle(r, 6);
    }
    g.setColour(encima ? p.texto : p.texto.withAlpha(0.85f));
    const auto c = r.getCentre();
    if (icono_ == Icono::Rueda) {
        juce::Path rueda;
        const int dientes = 8;
        const float exterior = 8.5f, interior = 6.4f;
        for (int i = 0; i < dientes * 4; ++i) {
            const float a = juce::MathConstants<float>::twoPi * i / (dientes * 4.0f);
            const float rad = (i % 4 == 0 || i % 4 == 1) ? exterior : interior;
            const auto pt = c + juce::Point<float>(std::cos(a), std::sin(a)) * rad;
            if (i == 0) rueda.startNewSubPath(pt);
            else rueda.lineTo(pt);
        }
        rueda.closeSubPath();
        g.strokePath(rueda, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved));
        g.drawEllipse(c.x - 2.8f, c.y - 2.8f, 5.6f, 5.6f, 1.5f);
    } else if (icono_ == Icono::Reloj) {
        g.drawEllipse(c.x - 8, c.y - 8, 16, 16, 1.5f);
        g.drawLine(c.x, c.y - 4.5f, c.x, c.y, 1.5f);
        g.drawLine(c.x, c.y, c.x + 3.5f, c.y + 2.5f, 1.5f);
    } else {
        g.drawLine(c.x - 5, c.y - 5, c.x + 5, c.y + 5, 1.6f);
        g.drawLine(c.x + 5, c.y - 5, c.x - 5, c.y + 5, 1.6f);
    }
}

// ==================================================================== FilaOpcion

FilaOpcion::FilaOpcion(Editor& e, int indice) : editor_(e), indice_(indice) {}

const Opcion* FilaOpcion::opcion() const { return editor_.proc.opcion(indice_); }

juce::Rectangle<int> FilaOpcion::zonaRoll() const {
    return getLocalBounds().reduced(14, 8).withTrimmedLeft(156).withTrimmedRight(44 + 10 + 34 + 12);
}
juce::Rectangle<int> FilaOpcion::zonaAsa() const {
    return juce::Rectangle<int>(getWidth() - 14 - 44, getHeight() / 2 - 22, 44, 44);
}
juce::Rectangle<int> FilaOpcion::zonaPlay() const {
    return juce::Rectangle<int>(getWidth() - 14 - 44 - 10 - 34, getHeight() / 2 - 17, 34, 34);
}
juce::Rectangle<int> FilaOpcion::celda(int c) const {
    const auto roll = zonaRoll();
    const float ancho = roll.getWidth() / static_cast<float>(kCompases);
    return juce::Rectangle<float>(roll.getX() + c * ancho + 1, static_cast<float>(roll.getBottom() - 16), ancho - 2, 16)
        .toNearestInt();
}

FilaOpcion::Zona FilaOpcion::zonaEn(juce::Point<int> p, int* compas) const {
    if (!opcion()) return Zona::Nada;
    if (zonaPlay().contains(p)) return Zona::Play;
    if (zonaAsa().contains(p)) return Zona::Asa;
    for (int c = 0; c < kCompases; ++c)
        if (celda(c).contains(p)) {
            if (compas) *compas = c;
            return Zona::Candado;
        }
    if (zonaRoll().contains(p)) return Zona::Roll;
    return Zona::Nada;
}

juce::String FilaOpcion::getTooltip() {
    const auto* o = opcion();
    if (!o) return {};
    const auto pos = getMouseXYRelative();
    int c = 0;
    switch (zonaEn(pos, &c)) {
        case Zona::Play:
            return editor_.proc.sonando() == indice_ ? tx("Parar") : tx("Escuchar la opción (al tempo de FL, en bucle)");
        case Zona::Candado:
            return ((o->bloqueados >> c) & 1) ? tx("Compás con candado: al generar se queda igual. Pulsa para quitarlo.")
                                               : tx("Pon un candado: al generar, este compás se queda igual y el resto cambia.");
        case Zona::Roll:
        case Zona::Asa:
            return tx("Arrastra la opción al Piano Roll o a la Playlist de FL");
        case Zona::Nada:
            break;
    }
    if (pos.x < 160 && o->puntuacion > 0)
        return tx("Puntuación según tus reglas (0–100): armonía, riqueza, ritmo, voces y estructura");
    return {};
}

void FilaOpcion::paint(juce::Graphics& g) {
    PMIDI_AMBITO("Fila::paint");
    const auto& p = editor_.aspecto.p();
    const auto& a = editor_.aspecto;
    const bool encima = isMouseOver(true);
    auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(p.barra);
    g.fillRoundedRectangle(r, 8);
    g.setColour(encima ? p.borde2 : p.borde);
    g.drawRoundedRectangle(r, 8, 1);

    const auto* o = opcion();
    const bool hay = o != nullptr;
    const bool suena = hay && editor_.proc.sonando() == indice_;
    auto izq = getLocalBounds().reduced(18, 0).withWidth(140);
    const int cy = getHeight() / 2;
    g.setColour(p.texto);
    g.setFont(a.fuente(Fuente::Seminegrita, 15.5f));
    textoEn(g, tx("Opción ") + juce::String(indice_ + 1), izq.withY(cy - 27).withHeight(20), juce::Justification::centredLeft);
    if (hay && o->puntuacion > 0) {
        g.setColour(p.texto2);
        g.setFont(a.fuente(Fuente::Numeros, 11.5f));
        textoEn(g, juce::String(juce::roundToInt(o->puntuacion)), izq.withY(cy - 27).withHeight(20), juce::Justification::centredRight);
    }
    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Normal, 13.0f));
    textoEn(g, hay ? editor_.caracter(indice_) : tx("—"), izq.withY(cy - 5).withHeight(18), juce::Justification::centredLeft);
    g.setFont(a.fuente(Fuente::Normal, 11.5f));
    if (hay) textoEn(g, editor_.detalle(indice_), izq.withY(cy + 14).withHeight(16), juce::Justification::centredLeft);

    // Mini piano roll: fila de acordes, notas y números de compás (candados).
    const auto roll = zonaRoll();
    const auto acordesZona = roll.withHeight(14);
    const auto notasZona = roll.withTrimmedTop(16).withTrimmedBottom(20);
    g.setColour(p.control);
    g.fillRoundedRectangle(notasZona.toFloat(), 4);
    const float anchoCompas = roll.getWidth() / static_cast<float>(kCompases);
    const int bloqueados = hay ? o->bloqueados : 0;
    for (int c = 0; c < kCompases; ++c) {
        const bool fijo = (bloqueados >> c) & 1;
        const auto cel = celda(c).toFloat();
        if (fijo) {  // compás con candado: celda marcada y fondo del compás un poco más claro
            g.setColour(p.acento.withAlpha(0.07f));
            g.fillRect(juce::Rectangle<float>(roll.getX() + c * anchoCompas, static_cast<float>(notasZona.getY()), anchoCompas,
                                              static_cast<float>(notasZona.getHeight())));
            g.setColour(p.acento.withAlpha(0.22f));
        } else {
            g.setColour(p.control);
        }
        g.fillRoundedRectangle(cel, 3);
        const bool sobre = encima_ == Zona::Candado && cel.contains(getMouseXYRelative().toFloat());
        if (fijo || sobre) {
            g.setColour(fijo ? p.acento.withAlpha(0.6f) : p.borde2);
            g.drawRoundedRectangle(cel.reduced(0.5f), 3, 1);
        }
        g.setColour(fijo ? p.texto : p.texto2);
        g.setFont(a.fuente(Fuente::Numeros, 10.5f));
        if (fijo || sobre) {
            // Candado pequeño a la izquierda del número.
            const float x = cel.getCentreX() - 12, y = cel.getCentreY();
            g.drawRoundedRectangle(x - 3.5f, y - 1.0f, 7.0f, 5.5f, 1.0f, 1.1f);
            juce::Path arco;
            arco.addCentredArc(x, y - 1.0f, 2.2f, 2.6f, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
            g.strokePath(arco, juce::PathStrokeType(1.1f));
            textoEn(g, juce::String(c + 1), cel.toNearestInt().withTrimmedLeft(10), juce::Justification::centred);
        } else {
            textoEn(g, juce::String(c + 1), cel.toNearestInt(), juce::Justification::centred);
        }
        if (c) {
            g.setColour(c == 4 ? p.borde2.brighter(0.25f) : p.borde2);
            const float x = roll.getX() + c * anchoCompas;
            g.drawVerticalLine(juce::roundToInt(x), static_cast<float>(notasZona.getY()), static_cast<float>(notasZona.getBottom()));
        }
    }
    if (!hay) {
        g.setColour(p.texto2);
        g.setFont(a.fuente(Fuente::Normal, 12.5f));
        textoEn(g, editor_.proc.buscando() ? tx("Buscando…") : tx("Pulsa «Generar» para crear las opciones"), notasZona,
                juce::Justification::centred);
    } else {
        int lo = 127, hi = 0;
        for (const auto& n : o->notas) {
            lo = std::min(lo, n.altura);
            hi = std::max(hi, n.altura);
        }
        lo -= 1;
        hi += 1;
        const float total = static_cast<float>(kCompases * kCompas);
        const auto zona = notasZona.toFloat().reduced(2, 4);
        const float altoNota = std::max(2.0f, std::min(4.0f, zona.getHeight() / static_cast<float>(hi - lo + 1)));
        for (const auto& n : o->notas) {
            const float x = zona.getX() + zona.getWidth() * n.inicio / total;
            const float w = std::max(2.0f, zona.getWidth() * n.duracion / total - 1.0f);
            const float y = zona.getBottom() - (n.altura - lo) / static_cast<float>(hi - lo) * (zona.getHeight() - altoNota) - altoNota;
            g.setColour(p.acento.withAlpha(0.55f + 0.45f * n.velocity / 127.0f));
            g.fillRoundedRectangle(x, y, w, altoNota, 1.0f);
        }
        // Nombre de cada acorde donde empieza.
        g.setFont(a.fuente(Fuente::Numeros, 10.0f));
        g.setColour(p.texto2);
        for (const auto& ac : o->acordes) {
            const float x = roll.getX() + ac.inicio / 4.0f * anchoCompas;
            const float w = ac.duracion / 4.0f * anchoCompas;
            textoEn(g, utf8(simbolo(ac.grado, ac.tipo)),
                    juce::Rectangle<float>(x + 2, static_cast<float>(acordesZona.getY()), w - 4, 14).toNearestInt(),
                    juce::Justification::centredLeft);
        }
        if (suena) {  // por dónde va la escucha
            const float x = notasZona.getX() + static_cast<float>(editor_.proc.posicionEscucha()) * notasZona.getWidth();
            g.setColour(p.texto);
            g.drawLine(x, static_cast<float>(notasZona.getY()), x, static_cast<float>(notasZona.getBottom()), 1.5f);
        }
    }

    // Botón de escucha.
    const auto play = zonaPlay().toFloat();
    const bool sobrePlay = encima_ == Zona::Play;
    g.setColour(suena ? p.acento.withAlpha(0.22f) : p.control);
    g.fillEllipse(play);
    g.setColour(suena ? p.acento.withAlpha(0.7f) : sobrePlay && hay ? p.texto2 : p.borde2);
    g.drawEllipse(play.reduced(0.5f), 1);
    g.setColour(hay ? p.texto : p.texto2);
    const auto c = play.getCentre();
    if (suena) {
        g.fillRoundedRectangle(c.x - 4.5f, c.y - 5.5f, 3.2f, 11, 1);
        g.fillRoundedRectangle(c.x + 1.3f, c.y - 5.5f, 3.2f, 11, 1);
    } else {
        juce::Path t;
        t.addTriangle(c.x - 3.5f, c.y - 6, c.x - 3.5f, c.y + 6, c.x + 6, c.y);
        g.fillPath(t);
    }

    // Asa para arrastrar.
    const auto asa = zonaAsa().toFloat();
    g.setColour(p.control);
    g.fillRoundedRectangle(asa, 6);
    g.setColour(encima_ == Zona::Asa && hay ? p.texto2 : p.borde2);
    g.drawRoundedRectangle(asa.reduced(0.5f), 6, 1);
    g.setColour(hay ? p.texto : p.texto2);
    for (int fila = 0; fila < 3; ++fila)
        for (int col = 0; col < 2; ++col)
            g.fillEllipse(asa.getCentreX() - 4.0f + col * 6.0f, asa.getCentreY() - 7.0f + fila * 6.0f, 2.6f, 2.6f);
}

void FilaOpcion::mouseMove(const juce::MouseEvent& e) {
    const auto z = zonaEn(e.getPosition());
    setMouseCursor(z == Zona::Roll || z == Zona::Asa ? juce::MouseCursor::DraggingHandCursor
                   : z == Zona::Play || z == Zona::Candado ? juce::MouseCursor::PointingHandCursor
                                                            : juce::MouseCursor::NormalCursor);
    if (z != encima_ || z == Zona::Candado) {
        encima_ = z;
        repaint();
    }
}

void FilaOpcion::mouseDown(const juce::MouseEvent&) { arrastrando_ = false; }

void FilaOpcion::mouseDrag(const juce::MouseEvent& e) {
    const auto z = zonaEn(e.getMouseDownPosition());
    if (arrastrando_ || (z != Zona::Roll && z != Zona::Asa) || e.getDistanceFromDragStart() < 4) return;
    const auto archivo = editor_.proc.midiTemporal(indice_);
    if (!archivo.existsAsFile()) return;
    arrastrando_ = true;
    juce::DragAndDropContainer::performExternalDragDropOfFiles({archivo.getFullPathName()}, false, this);
}

void FilaOpcion::mouseUp(const juce::MouseEvent& e) {
    const bool eraArrastre = arrastrando_ || e.getDistanceFromDragStart() >= 4;
    arrastrando_ = false;
    if (eraArrastre) return;
    int c = 0;
    switch (zonaEn(e.getPosition(), &c)) {
        case Zona::Play: editor_.proc.escuchar(indice_); break;
        case Zona::Candado: editor_.proc.alternarCandado(indice_, c); break;
        case Zona::Roll:
        case Zona::Asa:
        case Zona::Nada: break;
    }
}

// ==================================================================== ListaOpciones

ListaOpciones::ListaOpciones(Editor& e) {
    for (int i = 0; i < kLista; ++i) {
        filas_[static_cast<size_t>(i)] = std::make_unique<FilaOpcion>(e, i);
        addChildComponent(*filas_[static_cast<size_t>(i)]);
    }
}

void ListaOpciones::ponerVisibles(int n, int altoFila) {
    visibles_ = std::clamp(n, 1, kLista);
    alto_ = altoFila;
    for (int i = 0; i < kLista; ++i) filas_[static_cast<size_t>(i)]->setVisible(i < visibles_);
    setSize(getWidth(), visibles_ * alto_ + (visibles_ - 1) * 10);
    resized();
}

void ListaOpciones::resized() {
    for (int i = 0; i < kLista; ++i) filas_[static_cast<size_t>(i)]->setBounds(0, i * (alto_ + 10), getWidth(), alto_);
}

void ListaOpciones::repintarFilas() {
    for (auto& f : filas_)
        if (f->isVisible()) f->repaint();
}

// ==================================================================== BotonDesplegar

void BotonDesplegar::paintButton(juce::Graphics& g, bool encima, bool) {
    const auto& p = aspecto_.p();
    const bool abierto = getToggleState();
    const auto texto = abierto ? tx("Ocultar las 7 siguientes") : tx("Ver las 7 siguientes");
    const auto f = aspecto_.fuente(Fuente::Media, 12.5f);
    const float ancho = juce::GlyphArrangement::getStringWidth(f, texto) + 26;
    const auto r = getLocalBounds().toFloat().withSizeKeepingCentre(ancho + 20, static_cast<float>(getHeight()));
    if (encima && isEnabled()) {
        g.setColour(p.control);
        g.fillRoundedRectangle(r, 6);
    }
    g.setColour(isEnabled() ? (encima ? p.texto : p.texto2) : p.texto2.withAlpha(0.5f));
    g.setFont(f);
    g.drawText(texto, r.withTrimmedLeft(10).withTrimmedRight(22), juce::Justification::centred);
    juce::Path flecha;
    const float x = r.getRight() - 20, y = r.getCentreY(), s = abierto ? -1.0f : 1.0f;
    flecha.startNewSubPath(x - 4, y - 2 * s);
    flecha.lineTo(x, y + 2 * s);
    flecha.lineTo(x + 4, y - 2 * s);
    g.strokePath(flecha, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// ==================================================================== PanelAjustes

PanelAjustes::PanelAjustes(Editor& e) : editor_(e) {
    for (int m : kDesde) desde_.addItem(notaFL(m), m + 1);
    for (int m : kHasta) hasta_.addItem(notaFL(m), m + 1);
    auto alCambiarRango = [this](bool cambiaDesde) {
        auto& a = editor_.proc.ajustes;
        a.nota_min = desde_.getSelectedId() - 1;
        a.nota_max = hasta_.getSelectedId() - 1;
        if (a.nota_max - a.nota_min < 12) {  // al menos una octava
            if (cambiaDesde) a.nota_max = std::min(96, a.nota_min + 12);
            else a.nota_min = std::max(36, a.nota_max - 12);
            actualizar();
        }
    };
    desde_.onChange = [=] { alCambiarRango(true); };
    hasta_.onChange = [=] { alCambiarRango(false); };
    for (auto* s : {&swing_, &humanizar_, &variedad_}) {
        s->setSliderStyle(juce::Slider::LinearHorizontal);
        s->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s->setRange(0, 100, 1);
        addAndMakeVisible(*s);
    }
    swing_.onValueChange = [this] { editor_.proc.ajustes.swing = swing_.getValue(); repaint(); };
    humanizar_.onValueChange = [this] { editor_.proc.ajustes.humanizar = humanizar_.getValue(); repaint(); };
    variedad_.onValueChange = [this] {
        editor_.proc.ajustes.variedad = variedad_.getValue();
        repaint();
        if (auto* c = getParentComponent()) c->repaint();
    };
    swing_.setTooltip(tx("Retrasa las corcheas y semicorcheas débiles. Tus proyectos van rectos (0 %)."));
    humanizar_.setTooltip(tx("Pequeñas variaciones de tiempo y de fuerza. Tus proyectos van cuantizados (0 %)."));
    variedad_.setTooltip(tx("0: como tus proyectos tal cual · 50: lo aprobado en la maqueta v6 · 100: más movimiento"));
    addAndMakeVisible(desde_);
    addAndMakeVisible(hasta_);
    sierra_.setButtonText(tx("Sierra"));
    piano_.setButtonText(tx("Piano"));
    sierra_.setTooltip(tx("Dos ondas de sierra desafinadas, como en la página de escucha"));
    piano_.setTooltip(tx("Un piano sencillo"));
    for (auto* b : {&sierra_, &piano_}) {
        b->setClickingTogglesState(false);
        addAndMakeVisible(*b);
    }
    sierra_.onClick = [this] { editor_.cambiarSonido(Sonido::Sierra); actualizar(); };
    piano_.onClick = [this] { editor_.cambiarSonido(Sonido::Piano); actualizar(); };
    actualizar();
}

void PanelAjustes::actualizar() {
    const auto& a = editor_.proc.ajustes;
    desde_.setSelectedId(a.nota_min + 1, juce::dontSendNotification);
    hasta_.setSelectedId(a.nota_max + 1, juce::dontSendNotification);
    swing_.setValue(a.swing, juce::dontSendNotification);
    humanizar_.setValue(a.humanizar, juce::dontSendNotification);
    variedad_.setValue(a.variedad, juce::dontSendNotification);
    sierra_.setToggleState(a.sonido == Sonido::Sierra, juce::dontSendNotification);
    piano_.setToggleState(a.sonido == Sonido::Piano, juce::dontSendNotification);
    repaint();
}

void PanelAjustes::resized() {
    desde_.setBounds(193, 45, 52, 28);
    hasta_.setBounds(291, 45, 52, 28);
    swing_.setBounds(14, 104, 332, 20);
    humanizar_.setBounds(14, 155, 332, 20);
    variedad_.setBounds(74, 212, 272, 20);
    sierra_.setBounds(203, 266, 68, 28);
    piano_.setBounds(277, 266, 68, 28);
}

void PanelAjustes::paint(juce::Graphics& g) {
    PMIDI_AMBITO("PanelAjustes::paint");
    const auto& p = editor_.aspecto.p();
    const auto& a = editor_.aspecto;
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(p.barra);
    g.fillRoundedRectangle(r, 8);
    g.setColour(p.borde2);
    g.drawRoundedRectangle(r, 8, 1);

    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Seminegrita, 11.0f).withExtraKerningFactor(0.12f));
    g.drawText(tx("AJUSTES DE GENERACIÓN"), 17, 14, 320, 16, juce::Justification::centredLeft);

    g.setColour(p.texto);
    g.setFont(a.fuente(Fuente::Seminegrita, 13.5f));
    g.drawText(tx("Rango de octavas"), 17, 45, 140, 28, juce::Justification::centredLeft);
    g.drawText(tx("Swing"), 17, 82, 160, 20, juce::Justification::centredLeft);
    g.drawText(tx("Humanización"), 17, 133, 160, 20, juce::Justification::centredLeft);
    g.drawText(tx("Variedad"), 77, 192, 120, 20, juce::Justification::centredLeft);
    g.drawText(tx("Sonido de la escucha"), 17, 266, 180, 28, juce::Justification::centredLeft);
    g.setColour(p.borde);
    g.drawHorizontalLine(252, 17, static_cast<float>(getWidth() - 17));
    g.setColour(p.texto);
    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Normal, 12.5f));
    g.drawText(tx("Desde"), 150, 45, 40, 28, juce::Justification::centredRight);
    g.drawText(tx("Hasta"), 248, 45, 40, 28, juce::Justification::centredRight);
    g.drawText(tx("entre las opciones"), 180, 192, 163, 20, juce::Justification::centredRight);
    g.setFont(a.fuente(Fuente::Numeros, 12.5f));
    g.drawText(juce::String(juce::roundToInt(swing_.getValue())) + " %", 263, 82, 80, 20, juce::Justification::centredRight);
    g.drawText(juce::String(juce::roundToInt(humanizar_.getValue())) + " %", 263, 133, 80, 20, juce::Justification::centredRight);

    // Anillo de variedad.
    const juce::Rectangle<float> anillo(17, 190, 48, 48);
    g.setColour(p.borde);
    g.drawEllipse(anillo.reduced(3), 5);
    juce::Path arco;
    const float fin = juce::MathConstants<float>::twoPi * static_cast<float>(variedad_.getValue() / 100.0);
    arco.addCentredArc(anillo.getCentreX(), anillo.getCentreY(), 21, 21, 0, 0, fin, true);
    g.setColour(p.acento);
    g.strokePath(arco, juce::PathStrokeType(5, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    g.setColour(p.texto);
    g.setFont(a.fuente(Fuente::Numeros, 12.0f));
    g.drawText(juce::String(juce::roundToInt(variedad_.getValue())), anillo, juce::Justification::centred);
}

// ==================================================================== PanelConfiguracion

PanelConfiguracion::PanelConfiguracion(Editor& e)
    : editor_(e), cerrar_(BotonIcono::Icono::Cerrar, e.aspecto), listo_(tx("Listo")) {
    listo_.getProperties().set("principal", true);
    auto* contenido = &editor_;
    cerrar_.onClick = [this] {
        if (auto* c = findParentComponentOfClass<Contenido>()) c->cerrarPaneles();
    };
    listo_.onClick = cerrar_.onClick;
    (void)contenido;
    addAndMakeVisible(cerrar_);
    addAndMakeVisible(listo_);
}

juce::Rectangle<int> PanelConfiguracion::tarjeta(int i) const {
    return {17 + (i % 2) * 207, 80 + (i / 2) * 48, 199, 40};
}
juce::Rectangle<int> PanelConfiguracion::tamano(int i) const { return {17 + i * 79, 209, 71, 32}; }

void PanelConfiguracion::resized() {
    cerrar_.setBounds(getWidth() - 40, 9, 28, 28);
    listo_.setBounds(getWidth() - 80, getHeight() - 46, 63, 32);
}

void PanelConfiguracion::paint(juce::Graphics& g) {
    const auto& p = editor_.aspecto.p();
    const auto& a = editor_.aspecto;
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(p.barra);
    g.fillRoundedRectangle(r, 10);
    g.setColour(p.borde2);
    g.drawRoundedRectangle(r, 10, 1);
    g.setColour(p.borde);
    g.drawHorizontalLine(44, 1, getWidth() - 1.0f);
    g.drawHorizontalLine(getHeight() - 60, 1, getWidth() - 1.0f);

    g.setColour(p.texto);
    g.setFont(a.fuente(Fuente::Seminegrita, 15.0f));
    g.drawText(tx("Configuración"), 17, 0, 300, 44, juce::Justification::centredLeft);
    g.setFont(a.fuente(Fuente::Seminegrita, 13.5f));
    g.drawText(tx("Paleta de color"), 17, 56, 300, 18, juce::Justification::centredLeft);
    g.drawText(tx("Tamaño de la ventana"), 17, 185, 300, 18, juce::Justification::centredLeft);

    auto radio = [&](juce::Rectangle<int> caja, bool marcado) {
        const auto c = juce::Rectangle<float>(caja.getX() + 12.0f, caja.getCentreY() - 7.0f, 14, 14);
        g.setColour(marcado ? p.acento : p.texto2);
        g.drawEllipse(c, 1.5f);
        if (marcado) g.fillEllipse(c.reduced(3.5f));
    };
    for (int i = 0; i < 4; ++i) {
        const auto& pal = paletas()[static_cast<size_t>(i)];
        const auto t = tarjeta(i);
        const bool marcada = &pal == &p;
        g.setColour(marcada ? p.borde : p.control);
        g.fillRoundedRectangle(t.toFloat(), 6);
        g.setColour(marcada ? p.texto2 : p.borde2);
        g.drawRoundedRectangle(t.toFloat().reduced(0.5f), 6, 1);
        radio(t, marcada);
        g.setColour(p.texto);
        g.setFont(a.fuente(Fuente::Normal, 13.5f));
        g.drawText(pal.nombre, t.withTrimmedLeft(34), juce::Justification::centredLeft);
        const juce::Colour muestras[3] = {pal.fondo, pal.control, pal.acento};
        for (int k = 0; k < 3; ++k) {
            const juce::Rectangle<float> m(t.getRight() - 64.0f + k * 17.0f, t.getCentreY() - 7.0f, 14, 14);
            g.setColour(muestras[k]);
            g.fillRoundedRectangle(m, 3);
            g.setColour(p.borde2);
            g.drawRoundedRectangle(m, 3, 1);
        }
    }
    for (int i = 0; i < 4; ++i) {
        const auto t = tamano(i);
        const bool marcado = std::abs(editor_.escala() - kTamanos[static_cast<size_t>(i)]) < 0.02;
        g.setColour(marcado ? p.borde : p.control);
        g.fillRoundedRectangle(t.toFloat(), 6);
        g.setColour(marcado ? p.texto2 : p.borde2);
        g.drawRoundedRectangle(t.toFloat().reduced(0.5f), 6, 1);
        radio(t, marcado);
        g.setColour(p.texto);
        g.setFont(a.fuente(Fuente::Numeros, 12.5f));
        g.drawText(juce::String(juce::roundToInt(kTamanos[static_cast<size_t>(i)] * 100)) + " %", t.withTrimmedLeft(30),
                   juce::Justification::centredLeft);
    }
    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Normal, 12.5f));
    g.drawText(tx("También puedes arrastrar la esquina inferior derecha del plugin."), 17, 248, 400, 20,
               juce::Justification::centredLeft);
}

void PanelConfiguracion::mouseUp(const juce::MouseEvent& e) {
    for (int i = 0; i < 4; ++i) {
        if (tarjeta(i).contains(e.getPosition())) editor_.ponerPaleta(paletas()[static_cast<size_t>(i)].id);
        if (tamano(i).contains(e.getPosition())) editor_.ponerEscala(kTamanos[static_cast<size_t>(i)]);
    }
}

// ==================================================================== PanelHistorial

namespace {

const char* const kMeses[12] = {"ene.", "feb.", "mar.", "abr.", "may.", "jun.", "jul.", "ago.", "sep.", "oct.", "nov.", "dic."};

// "2026-12-22T19:40:05" -> "22 dic. · 19:40"
juce::String fechaCorta(const std::string& iso) {
    if (iso.size() < 16) return utf8(iso);
    const int mes = std::clamp(std::atoi(iso.substr(5, 2).c_str()), 1, 12);
    return juce::String(std::atoi(iso.substr(8, 2).c_str())) + " " + kMeses[mes - 1] + tx(" · ") + utf8(iso.substr(11, 5));
}

}  // namespace

PanelHistorial::PanelHistorial(Editor& e) : editor_(e), cerrar_(BotonIcono::Icono::Cerrar, e.aspecto), lista_(e) {
    cerrar_.onClick = [this] { editor_.contenidoCerrarPaneles(); };
    listo_.setButtonText(tx("Cerrar"));
    listo_.getProperties().set("principal", true);
    listo_.onClick = [this] { editor_.contenidoCerrarPaneles(); };
    borrar_.onClick = [this] {
        if (!confirmar_) {
            confirmar_ = true;
            actualizar();
            return;
        }
        editor_.proc.borrarHistorial();
        confirmar_ = false;
        actualizar();
    };
    vista_.setViewedComponent(&lista_, false);
    vista_.setScrollBarsShown(true, false);
    vista_.setScrollBarThickness(8);
    for (auto* c : std::initializer_list<juce::Component*>{&cerrar_, &listo_, &borrar_, &vista_}) addAndMakeVisible(c);
    actualizar();
}

void PanelHistorial::actualizar() {
    const auto n = editor_.proc.historialDisco().size();
    borrar_.setButtonText(confirmar_ ? tx("¿Seguro? Pulsa otra vez") : tx("Borrar historial"));
    borrar_.setEnabled(n > 0);
    lista_.setSize(vista_.getWidth() - 10, std::max(1, static_cast<int>(n)) * Lista::kFila);
    lista_.repaint();
    repaint();
}

void PanelHistorial::resized() {
    cerrar_.setBounds(getWidth() - 16 - 28, 14, 28, 28);
    vista_.setBounds(16, 58, getWidth() - 32, getHeight() - 58 - 64);
    borrar_.setBounds(16, getHeight() - 48, 190, 32);
    listo_.setBounds(getWidth() - 16 - 100, getHeight() - 48, 100, 32);
    actualizar();
}

void PanelHistorial::paint(juce::Graphics& g) {
    const auto& p = editor_.aspecto.p();
    const auto& a = editor_.aspecto;
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(p.barra);
    g.fillRoundedRectangle(r, 10);
    g.setColour(p.borde2);
    g.drawRoundedRectangle(r, 10, 1);
    g.setColour(p.texto);
    g.setFont(a.fuente(Fuente::Seminegrita, 16.0f));
    g.drawText(tx("Historial"), 18, 14, 200, 28, juce::Justification::centredLeft);
    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Normal, 12.0f));
    const auto n = editor_.proc.historialDisco().size();
    g.drawText(juce::String(static_cast<int>(n)) + (n == 1 ? tx(" generación guardada") : tx(" generaciones guardadas")) +
                   tx(" (máximo ") + juce::String(static_cast<int>(Procesador::kMaxHistorial)) + tx(") · pulsa una para recuperarla"),
               110, 14, getWidth() - 170, 28, juce::Justification::centredLeft);
    g.setColour(p.borde);
    g.drawHorizontalLine(50, 0, static_cast<float>(getWidth()));
    g.drawHorizontalLine(getHeight() - 60, 0, static_cast<float>(getWidth()));
}

int PanelHistorial::Lista::filaEn(int y) const {
    const int n = static_cast<int>(editor_.proc.historialDisco().size());
    const int f = y / kFila;
    return f >= 0 && f < n ? f : -1;
}

void PanelHistorial::Lista::paint(juce::Graphics& g) {
    const auto& p = editor_.aspecto.p();
    const auto& a = editor_.aspecto;
    const auto& gens = editor_.proc.historialDisco();
    if (gens.empty()) {
        g.setColour(p.texto2);
        g.setFont(a.fuente(Fuente::Normal, 13.0f));
        g.drawText(tx("Todavía no hay nada. Cada vez que pulsas «Generar», se guarda aquí."), getLocalBounds(),
                   juce::Justification::centred);
        return;
    }
    const int n = static_cast<int>(gens.size());
    for (int f = 0; f < n; ++f) {
        const auto& gen = gens[static_cast<size_t>(n - 1 - f)];  // la más reciente arriba
        const auto fila = juce::Rectangle<int>(0, f * kFila, getWidth(), kFila).reduced(0, 3);
        g.setColour(f == encima_ ? p.borde : p.control);
        g.fillRoundedRectangle(fila.toFloat(), 6);
        g.setColour(p.texto);
        g.setFont(a.fuente(Fuente::Media, 13.0f));
        const auto& estilos = editor_.proc.reglas().estilos;
        const auto it = estilos.find(gen.estilo);
        const juce::String estilo = it == estilos.end() ? utf8(gen.estilo) : utf8(it->second.nombre);
        g.drawText(estilo + tx(" · ") + utf8(nombreNota(gen.tonica)) + tx(" menor"), fila.withTrimmedLeft(14).withWidth(220),
                   juce::Justification::centredLeft);
        g.setColour(p.texto2);
        g.setFont(a.fuente(Fuente::Normal, 12.0f));
        double mejor = 0;
        for (const auto& o : gen.opciones) mejor = std::max(mejor, o.puntuacion);
        juce::String info = juce::String(static_cast<int>(gen.opciones.size())) + tx(" opciones");
        if (mejor > 0) info += tx(" · la mejor, ") + juce::String(juce::roundToInt(mejor));
        info += tx(" · ") + juce::String(juce::roundToInt(gen.bpm)) + " BPM";
        g.drawText(info, fila.withTrimmedLeft(230).withWidth(220), juce::Justification::centredLeft);
        g.setFont(a.fuente(Fuente::Numeros, 11.5f));
        g.drawText(fechaCorta(gen.fecha), fila.withTrimmedRight(14), juce::Justification::centredRight);
    }
}

void PanelHistorial::Lista::mouseMove(const juce::MouseEvent& e) {
    const int f = filaEn(e.y);
    if (f != encima_) {
        encima_ = f;
        setMouseCursor(f >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void PanelHistorial::Lista::mouseExit(const juce::MouseEvent&) {
    encima_ = -1;
    repaint();
}

void PanelHistorial::Lista::mouseUp(const juce::MouseEvent& e) {
    const int f = filaEn(e.y);
    if (f < 0 || e.getDistanceFromDragStart() > 4) return;
    const auto n = editor_.proc.historialDisco().size();
    editor_.proc.recuperar(n - 1 - static_cast<size_t>(f));
    editor_.contenidoCerrarPaneles();
}

// ==================================================================== Contenido

Contenido::Contenido(Editor& e)
    : editor_(e), config_(BotonIcono::Icono::Rueda, e.aspecto), historial_(BotonIcono::Icono::Reloj, e.aspecto), lista_(e),
      desplegar_(e.aspecto) {
    int id = 1;
    for (const auto& [k, s] : editor_.proc.reglas().estilos) estilo_.addItem(utf8(s.nombre), id++);
    for (int i = 0; i < 12; ++i) tonalidad_.addItem(kNotasFL[i], i + 1);
    escala_.addItem(tx("Menor natural"), 1);
    escala_.setSelectedId(1, juce::dontSendNotification);
    escala_.setEnabled(false);
    escala_.setTooltip(tx("El selector de escala y modo llegará en una versión futura"));
    estilo_.onChange = [this] {
        int i = 1;
        for (const auto& [k, s] : editor_.proc.reglas().estilos)
            if (i++ == estilo_.getSelectedId()) editor_.proc.ajustes.estilo = k;
    };
    tonalidad_.onChange = [this] { editor_.proc.ajustes.tonica = tonalidad_.getSelectedId() - 1; };
    estilo_.setTooltip(tx("Estilo de tus proyectos"));
    tonalidad_.setTooltip(tx("Tónica de la escala menor"));

    ajustes_.setButtonText(tx("Ajustes"));
    ajustes_.getProperties().set("flecha", true);
    ajustes_.onClick = [this] { panelAjustes_ ? cerrarPaneles() : abrirAjustes(); };
    generar_.setButtonText(tx("Generar"));
    generar_.getProperties().set("principal", true);
    generar_.onClick = [this] { editor_.generar(); };
    generar_.setTooltip(tx("Busca durante 2 segundos y se queda con las 10 mejores según tus reglas (nunca repite una del historial). "
                           "Los compases con candado no cambian."));
    config_.onClick = [this] { abrirConfiguracion(); };
    config_.setTooltip(tx("Configuración"));
    historial_.onClick = [this] { abrirHistorial(); };
    historial_.setTooltip(tx("Historial: recupera generaciones anteriores"));
    desplegar_.setClickingTogglesState(false);
    desplegar_.onClick = [this] { desplegar(!desplegado_); };

    vista_.setViewedComponent(&lista_, false);
    vista_.setScrollBarsShown(false, false);
    vista_.setScrollBarThickness(8);
    for (auto* c : std::initializer_list<juce::Component*>{&estilo_, &tonalidad_, &escala_, &ajustes_, &generar_, &config_,
                                                           &historial_, &vista_, &desplegar_})
        addAndMakeVisible(c);
    actualizarFiltros();
    setSize(kAncho, kAlto);
}

void Contenido::actualizarFiltros() {
    int i = 1;
    for (const auto& [k, s] : editor_.proc.reglas().estilos) {
        if (k == editor_.proc.ajustes.estilo) estilo_.setSelectedId(i, juce::dontSendNotification);
        ++i;
    }
    tonalidad_.setSelectedId(editor_.proc.ajustes.tonica + 1, juce::dontSendNotification);
    if (panelAjustes_) panelAjustes_->actualizar();
    repaint();
}

void Contenido::actualizarOpciones() {
    PMIDI_AMBITO("actualizarOpciones");
    desplegar_.setEnabled(editor_.proc.numOpciones() > kOpciones);
    if (desplegado_ && editor_.proc.numOpciones() <= kOpciones) desplegar(false);
    repintarBusqueda();
    lista_.repintarFilas();
    repaint();
}

void Contenido::repintarBusqueda() {
    const bool busca = editor_.proc.buscando();
    generar_.setEnabled(!busca);
    generar_.setButtonText(busca ? tx("Buscando ") + juce::String(juce::roundToInt(editor_.proc.progresoBusqueda() * 100)) + " %"
                                 : tx("Generar"));
    repaint(generar_.getBounds().expanded(4));
    repaint(0, kAlto - 26, kAncho, 26);
}

void Contenido::desplegar(bool abierto) {
    desplegado_ = abierto;
    desplegar_.setToggleState(abierto, juce::dontSendNotification);
    vista_.setScrollBarsShown(abierto, false);
    resized();
    // Al abrir, baja hasta la opción 4 (las 3 primeras ya se veían); al cerrar, vuelve arriba.
    vista_.setViewPosition(0, abierto ? vista_.getViewHeight() + 10 : 0);
    repaint();
}

void Contenido::resized() {
    // Barra de filtros (y = 42..92): todo cabe en 820 px (en el boceto, «Generar» se cortaba).
    const int y = 53, h = 30;
    estilo_.setBounds(66, y, 150, h);
    tonalidad_.setBounds(302, y, 64, h);
    escala_.setBounds(422, y, 150, h);
    generar_.setBounds(kAncho - 16 - 112, y, 112, h);
    ajustes_.setBounds(generar_.getX() - 10 - 96, y, 96, h);
    config_.setBounds(kAncho - 16 - 32, 5, 32, 32);
    historial_.setBounds(config_.getX() - 4 - 32, 5, 32, 32);

    // Las 3 primeras ocupan la zona; con el desplegable abierto, la misma zona se desplaza por las 10.
    const int arriba = 92 + 32, abajo = kAlto - 26 - 6 - 26, sep = 10;
    const int alto = (abajo - arriba - sep * (kOpciones - 1)) / kOpciones;
    vista_.setBounds(16, arriba, kAncho - 32 + (desplegado_ ? 10 : 0), abajo - arriba);
    lista_.setSize(kAncho - 32, 1);
    lista_.ponerVisibles(desplegado_ ? std::max(kOpciones, editor_.proc.numOpciones()) : kOpciones, alto);
    desplegar_.setBounds((kAncho - 300) / 2, abajo + 2, 300, 24);

    if (velo_) velo_->setBounds(getLocalBounds());
    if (panelAjustes_) panelAjustes_->setBounds(ajustes_.getRight() - 360 + 50, 92 + 4, 360, PanelAjustes::kAlto);
    if (panelConfig_) panelConfig_->setBounds((kAncho - 440) / 2, (kAlto - 340) / 2, 440, 340);
    if (panelHistorial_) panelHistorial_->setBounds((kAncho - 560) / 2, (kAlto - 400) / 2, 560, 400);
}

void Contenido::paint(juce::Graphics& g) {
    PMIDI_AMBITO("Contenido::paint");
    const auto& p = editor_.aspecto.p();
    const auto& a = editor_.aspecto;
    g.fillAll(p.fondo);

    // Cabecera (42 px).
    g.setColour(p.barra);
    g.fillRect(0, 0, kAncho, 42);
    g.setColour(p.borde);
    g.drawHorizontalLine(42, 0, kAncho);
    g.setColour(p.acento);
    const float barras[4] = {6, 10, 14, 8};
    for (int i = 0; i < 4; ++i) g.fillRoundedRectangle(16.0f + i * 4.5f, 29.0f - barras[i], 3.0f, barras[i], 1.0f);
    g.setColour(p.texto);
    g.setFont(a.fuente(Fuente::Titulo, 17.0f));
    g.drawText("P.Midi", 41, 0, 80, 42, juce::Justification::centredLeft);
    const juce::Rectangle<float> pildora(100, 10, 112, 22);
    g.setColour(p.control);
    g.fillRoundedRectangle(pildora, 11);
    g.setColour(p.borde2);
    g.drawRoundedRectangle(pildora, 11, 1);
    const double bpm = editor_.bpmMostrado();
    g.setFont(a.fuente(Fuente::Numeros, 12.5f));
    g.setColour(p.texto);
    const auto textoBpm = bpm > 0 ? juce::String(bpm, std::abs(bpm - std::round(bpm)) < 0.05 ? 0 : 1) + " BPM" : juce::String("--- BPM");
    g.drawText(textoBpm, pildora.withTrimmedLeft(10).withWidth(62), juce::Justification::centredLeft);
    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Normal, 12.0f));
    g.drawText(bpm > 0 ? tx("de FL") : tx("sin FL"), pildora.withTrimmedLeft(72), juce::Justification::centredLeft);

    // Barra de filtros (50 px).
    g.setColour(p.barra);
    g.fillRect(0, 43, kAncho, 49);
    g.setColour(p.borde);
    g.drawHorizontalLine(92, 0, kAncho);
    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Normal, 13.5f));
    g.drawText(tx("Estilo"), 16, 53, 46, 30, juce::Justification::centredLeft);
    g.drawText(tx("Tonalidad"), 230, 53, 68, 30, juce::Justification::centredLeft);
    g.drawText(tx("Escala"), 378, 53, 42, 30, juce::Justification::centredLeft);

    // Línea de información.
    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Normal, 12.5f));
    const int n = editor_.proc.numOpciones();
    juce::String info = desplegado_ ? tx("Las ") + juce::String(n) + tx(" mejores") : tx("Las 3 mejores");
    info += tx(" · 8 compases · solo acordes");
    if (!desplegado_ && n > 0) info += tx(" · los números de compás son candados");
    g.drawText(info, 18, 96, 520, 26, juce::Justification::centredLeft);
    g.drawText(tx("Variedad ") + juce::String(juce::roundToInt(editor_.proc.ajustes.variedad)) + " %", kAncho - 218, 96, 200, 26,
               juce::Justification::centredRight);

    // Pie (26 px).
    g.setColour(p.barra);
    g.fillRect(0, kAlto - 26, kAncho, 26);
    g.setColour(p.borde);
    g.drawHorizontalLine(kAlto - 27, 0, kAncho);
    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Normal, 12.0f));
    const auto& aviso = editor_.proc.resultado().aviso;
    juce::String pie = aviso.empty() ? tx("Ninguna opción repite una del historial") : utf8(aviso);
    if (editor_.proc.buscando())
        pie = tx("Buscando: ") + juce::String(editor_.proc.candidatasBusqueda()) + tx(" candidatas puntuadas con tus reglas");
    g.drawText(pie, 18, kAlto - 26, 420, 26, juce::Justification::centredLeft);
    g.drawText(tx("Arrastra una opción al Piano Roll o a la Playlist"), kAncho - 30 - 380, kAlto - 26, 380, 26,
               juce::Justification::centredRight);
}

void Contenido::paintOverChildren(juce::Graphics& g) {
    PMIDI_AMBITO("Contenido::paintOver");
    // Flecha del botón «Ajustes» y chispa del botón «Generar» (encima de los botones).
    if (panelConfig_ || panelHistorial_) return;  // con una ventana abierta, el velo tapa los botones
    const auto& p = editor_.aspecto.p();
    const auto b = ajustes_.getBounds().toFloat();
    juce::Path f;
    const float s = panelAjustes_ ? -1.0f : 1.0f;  // apunta hacia arriba con el panel abierto
    f.startNewSubPath(b.getRight() - 20, b.getCentreY() - 2 * s);
    f.lineTo(b.getRight() - 16, b.getCentreY() + 2 * s);
    f.lineTo(b.getRight() - 12, b.getCentreY() - 2 * s);
    g.setColour(p.texto);
    g.strokePath(f, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (editor_.proc.buscando()) {  // barra de progreso dentro del botón
        const auto b2 = generar_.getBounds().toFloat().reduced(6, 0).removeFromBottom(3).translated(0, -3);
        g.setColour(p.botonTexto.withAlpha(0.25f));
        g.fillRoundedRectangle(b2, 1.5f);
        g.setColour(p.botonTexto);
        g.fillRoundedRectangle(b2.withWidth(b2.getWidth() * static_cast<float>(editor_.proc.progresoBusqueda())), 1.5f);
        return;
    }
    const auto c = generar_.getBounds().toFloat().withWidth(30).getCentre().translated(4, 0);
    g.setColour(p.botonTexto);
    for (int i = 0; i < 8; ++i) {
        const float a = juce::MathConstants<float>::pi * i / 4.0f;
        const float r1 = i % 2 ? 2.0f : 1.5f, r2 = i % 2 ? 4.2f : 5.5f;
        g.drawLine(c.x + r1 * std::cos(a), c.y + r1 * std::sin(a), c.x + r2 * std::cos(a), c.y + r2 * std::sin(a), 1.4f);
    }
}

void Contenido::abrirAjustes() {
    cerrarPaneles();
    velo_ = std::make_unique<Velo>(juce::Colours::transparentBlack, [this] { cerrarPaneles(); });
    panelAjustes_ = std::make_unique<PanelAjustes>(editor_);
    addAndMakeVisible(*velo_);
    addAndMakeVisible(*panelAjustes_);
    ajustes_.setToggleState(true, juce::dontSendNotification);
    ajustes_.toFront(false);  // pulsar otra vez «Ajustes» lo cierra
    resized();
}

void Contenido::abrirConfiguracion() {
    cerrarPaneles();
    velo_ = std::make_unique<Velo>(juce::Colours::black.withAlpha(0.45f), [this] { cerrarPaneles(); });
    panelConfig_ = std::make_unique<PanelConfiguracion>(editor_);
    addAndMakeVisible(*velo_);
    addAndMakeVisible(*panelConfig_);
    resized();
}

void Contenido::abrirHistorial() {
    cerrarPaneles();
    velo_ = std::make_unique<Velo>(juce::Colours::black.withAlpha(0.45f), [this] { cerrarPaneles(); });
    panelHistorial_ = std::make_unique<PanelHistorial>(editor_);
    addAndMakeVisible(*velo_);
    addAndMakeVisible(*panelHistorial_);
    resized();
}

void Contenido::cerrarPaneles() {
    panelAjustes_.reset();
    panelConfig_.reset();
    panelHistorial_.reset();
    velo_.reset();
    ajustes_.setToggleState(false, juce::dontSendNotification);
    repaint();
}

// ==================================================================== Editor

Editor::Editor(Procesador& p) : juce::AudioProcessorEditor(p), proc(p), contenido_(*this) {
    PMIDI_AMBITO("Editor::Editor");
    juce::PropertiesFile::Options o;
    o.applicationName = "P.Midi";
    o.folderName = "P.Midi";
    o.filenameSuffix = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    preferencias_ = std::make_unique<juce::PropertiesFile>(o);

    aspecto.ponerPaleta(paleta(preferencias_->getValue("paleta", "pizarra")));
    setLookAndFeel(&aspecto);
    contenido_.setLookAndFeel(&aspecto);
    addAndMakeVisible(contenido_);
    escala_ = juce::jlimit(0.75, 1.5, preferencias_->getDoubleValue("escala", 1.0));

    limites_.setFixedAspectRatio(static_cast<double>(Contenido::kAncho) / Contenido::kAlto);
    limites_.setSizeLimits(juce::roundToInt(Contenido::kAncho * 0.75), juce::roundToInt(Contenido::kAlto * 0.75),
                           juce::roundToInt(Contenido::kAncho * 1.5), juce::roundToInt(Contenido::kAlto * 1.5));
    setConstrainer(&limites_);
    setResizable(true, true);
    setSize(juce::roundToInt(Contenido::kAncho * escala_), juce::roundToInt(Contenido::kAlto * escala_));

    proc.addChangeListener(this);
    if (!proc.hayOpciones() && !proc.buscando()) proc.generar();  // al abrir por primera vez ya hay opciones
    bpmMostrado_ = proc.bpmAnfitrion();
    startTimerHz(4);
}

Editor::~Editor() {
    PMIDI_AMBITO("~Editor");
    proc.removeChangeListener(this);
    contenido_.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void Editor::resized() {
    PMIDI_AMBITO("Editor::resized");
    escala_ = getWidth() / static_cast<double>(Contenido::kAncho);
    contenido_.setTransform(juce::AffineTransform::scale(static_cast<float>(escala_)));
    contenido_.setBounds(0, 0, Contenido::kAncho, Contenido::kAlto);
    preferencias_->setValue("escala", escala_);
}

void Editor::generar() {
    contenido_.cerrarPaneles();
    proc.generar();
}

void Editor::ponerPaleta(const juce::String& id) {
    aspecto.ponerPaleta(paleta(id));
    preferencias_->setValue("paleta", id);
    sendLookAndFeelChange();
    contenido_.sendLookAndFeelChange();
    repaint();
    contenido_.repaint();
}

void Editor::ponerEscala(double escala) {
    setSize(juce::roundToInt(Contenido::kAncho * escala), juce::roundToInt(Contenido::kAlto * escala));
    contenido_.repaint();
}

void Editor::changeListenerCallback(juce::ChangeBroadcaster*) {
    PMIDI_AMBITO("changeListener");
    contenido_.actualizarFiltros();
    contenido_.actualizarOpciones();
    timerCallback();
}

void Editor::timerCallback() {
    PMIDI_AMBITO("timer");
    const double bpm = proc.bpmAnfitrion();
    if (std::abs(bpm - bpmMostrado_) > 1e-3) {
        bpmMostrado_ = bpm;
        contenido_.repaint(0, 0, 300, 42);
    }
    const bool busca = proc.buscando(), suena = proc.sonando() >= 0;
    if (busca) contenido_.repintarBusqueda();
    if (suena) contenido_.repintarEscucha();
    // Rápido (30 Hz) solo mientras busca o suena; si no, 4 Hz para el tempo.
    if ((busca || suena) != rapido_) {
        rapido_ = busca || suena;
        startTimerHz(rapido_ ? 30 : 4);
    }
}

void Editor::cambiarSonido(Sonido s) {
    proc.ajustes.sonido = s;
    const int i = proc.sonando();
    if (i >= 0) {  // vuelve a empezar con el sonido nuevo
        proc.pararEscucha();
        proc.escuchar(i);
    }
}

void Editor::contenidoCerrarPaneles() { contenido_.cerrarPaneles(); }

juce::String Editor::caracter(int opcion) const {
    const auto* x = proc.opcion(opcion);
    if (!x) return {};
    const auto& o = *x;
    if (o.ritmo == "amplio") return tx("Amplia");
    return medir(o).golpesPorCompas >= 2.6 ? tx("Movida") : tx("Rítmica");
}

juce::String Editor::detalle(int opcion) const {
    const auto* x = proc.opcion(opcion);
    if (!x) return {};
    const auto& o = *x;
    const std::string& v = o.variacion;
    juce::String var;
    if (v.rfind("compases 5–8 sobre otro grado", 0) == 0) var = tx("5–8 en otro grado");
    else if (v.rfind("compases 7–8", 0) == 0) var = tx("cambian el 7 y el 8");
    else if (v.rfind("compás 8 otro acorde", 0) == 0) var = tx("cambia el compás 8");
    else if (v.rfind("compás 8 otro color", 0) == 0) var = tx("color en el compás 8");
    else if (v.rfind("otro color", 0) == 0) var = tx("color en 5–8");
    else var = utf8(v);
    return juce::String(o.forma) + tx(" · ") + var;
}

}  // namespace pmidi
