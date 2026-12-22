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
    } else {
        g.drawLine(c.x - 5, c.y - 5, c.x + 5, c.y + 5, 1.6f);
        g.drawLine(c.x + 5, c.y - 5, c.x - 5, c.y + 5, 1.6f);
    }
}

// ==================================================================== FilaOpcion

FilaOpcion::FilaOpcion(Editor& e, int indice) : editor_(e), indice_(indice) {
    setTooltip(tx("Arrastra la opción al Piano Roll o a la Playlist de FL"));
}

juce::Rectangle<int> FilaOpcion::zonaRoll() const { return getLocalBounds().reduced(14, 10).withTrimmedLeft(156).withTrimmedRight(58); }
juce::Rectangle<int> FilaOpcion::zonaAsa() const {
    return juce::Rectangle<int>(getWidth() - 14 - 44, getHeight() / 2 - 22, 44, 44);
}

bool FilaOpcion::arrastrable(juce::Point<int> p) const {
    return editor_.proc.hayOpciones() && (zonaAsa().contains(p) || zonaRoll().contains(p));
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

    const bool hay = editor_.proc.hayOpciones();
    auto izq = getLocalBounds().reduced(18, 0).withWidth(140);
    g.setColour(p.texto);
    g.setFont(a.fuente(Fuente::Seminegrita, 15.5f));
    textoEn(g, tx("Opción ") + juce::String(indice_ + 1), izq.withY(getHeight() / 2 - 26).withHeight(20), juce::Justification::centredLeft);
    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Normal, 13.0f));
    textoEn(g, hay ? editor_.caracter(indice_) : tx("—"), izq.withY(getHeight() / 2 - 4).withHeight(18), juce::Justification::centredLeft);
    g.setFont(a.fuente(Fuente::Normal, 11.5f));
    if (hay) textoEn(g, editor_.detalle(indice_), izq.withY(getHeight() / 2 + 15).withHeight(16), juce::Justification::centredLeft);

    // Mini piano roll: fila de acordes, notas y números de compás.
    const auto roll = zonaRoll();
    const auto acordesZona = roll.withHeight(14);
    const auto numeros = roll.withTop(roll.getBottom() - 16);
    const auto notasZona = roll.withTrimmedTop(16).withTrimmedBottom(20);
    g.setColour(p.control);
    g.fillRoundedRectangle(notasZona.toFloat(), 4);
    const float anchoCompas = roll.getWidth() / static_cast<float>(kCompases);
    for (int c = 0; c < kCompases; ++c) {
        const auto celda = juce::Rectangle<float>(roll.getX() + c * anchoCompas + 1, static_cast<float>(numeros.getY()),
                                                  anchoCompas - 2, static_cast<float>(numeros.getHeight()));
        g.setColour(p.control);
        g.fillRoundedRectangle(celda, 3);
        g.setColour(p.texto2);
        g.setFont(a.fuente(Fuente::Numeros, 10.5f));
        textoEn(g, juce::String(c + 1), celda.toNearestInt(), juce::Justification::centred);
        if (c) {
            g.setColour(c == 4 ? p.borde2.brighter(0.25f) : p.borde2);
            const float x = roll.getX() + c * anchoCompas;
            g.drawVerticalLine(juce::roundToInt(x), static_cast<float>(notasZona.getY()), static_cast<float>(notasZona.getBottom()));
        }
    }
    if (!hay) {
        g.setColour(p.texto2);
        g.setFont(a.fuente(Fuente::Normal, 12.5f));
        textoEn(g, tx("Pulsa «Generar» para crear las 3 opciones"), notasZona, juce::Justification::centred);
    } else {
        const auto& o = editor_.proc.resultado().opciones[static_cast<size_t>(indice_)];
        int lo = 127, hi = 0;
        for (const auto& n : o.notas) {
            lo = std::min(lo, n.altura);
            hi = std::max(hi, n.altura);
        }
        lo -= 1;
        hi += 1;
        const float total = static_cast<float>(kCompases * kCompas);
        const auto zona = notasZona.toFloat().reduced(2, 4);
        const float altoNota = std::max(2.0f, std::min(4.0f, zona.getHeight() / static_cast<float>(hi - lo + 1)));
        for (const auto& n : o.notas) {
            const float x = zona.getX() + zona.getWidth() * n.inicio / total;
            const float w = std::max(2.0f, zona.getWidth() * n.duracion / total - 1.0f);
            const float y = zona.getBottom() - (n.altura - lo) / static_cast<float>(hi - lo) * (zona.getHeight() - altoNota) - altoNota;
            g.setColour(p.acento.withAlpha(0.55f + 0.45f * n.velocity / 127.0f));
            g.fillRoundedRectangle(x, y, w, altoNota, 1.0f);
        }
        // Nombre de cada acorde donde empieza.
        g.setFont(a.fuente(Fuente::Numeros, 10.0f));
        g.setColour(p.texto2);
        for (const auto& ac : o.acordes) {
            const float x = roll.getX() + ac.inicio / 4.0f * anchoCompas;
            const float w = ac.duracion / 4.0f * anchoCompas;
            textoEn(g, utf8(simbolo(ac.grado, ac.tipo)), juce::Rectangle<float>(x + 2, static_cast<float>(acordesZona.getY()), w - 4, 14).toNearestInt(),
                    juce::Justification::centredLeft);
        }
    }

    // Asa para arrastrar.
    const auto asa = zonaAsa().toFloat();
    g.setColour(p.control);
    g.fillRoundedRectangle(asa, 6);
    g.setColour(encima && hay ? p.texto2 : p.borde2);
    g.drawRoundedRectangle(asa.reduced(0.5f), 6, 1);
    g.setColour(hay ? p.texto : p.texto2);
    for (int fila = 0; fila < 3; ++fila)
        for (int col = 0; col < 2; ++col)
            g.fillEllipse(asa.getCentreX() - 4.0f + col * 6.0f, asa.getCentreY() - 7.0f + fila * 6.0f, 2.6f, 2.6f);
}

void FilaOpcion::mouseMove(const juce::MouseEvent& e) {
    setMouseCursor(arrastrable(e.getPosition()) ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}

void FilaOpcion::mouseDown(const juce::MouseEvent&) { arrastrando_ = false; }

void FilaOpcion::mouseDrag(const juce::MouseEvent& e) {
    if (arrastrando_ || !arrastrable(e.getMouseDownPosition()) || e.getDistanceFromDragStart() < 4) return;
    const auto archivo = editor_.proc.midiTemporal(indice_);
    if (!archivo.existsAsFile()) return;
    arrastrando_ = true;
    juce::DragAndDropContainer::performExternalDragDropOfFiles({archivo.getFullPathName()}, false, this);
}

void FilaOpcion::mouseUp(const juce::MouseEvent&) { arrastrando_ = false; }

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
    actualizar();
}

void PanelAjustes::actualizar() {
    const auto& a = editor_.proc.ajustes;
    desde_.setSelectedId(a.nota_min + 1, juce::dontSendNotification);
    hasta_.setSelectedId(a.nota_max + 1, juce::dontSendNotification);
    swing_.setValue(a.swing, juce::dontSendNotification);
    humanizar_.setValue(a.humanizar, juce::dontSendNotification);
    variedad_.setValue(a.variedad, juce::dontSendNotification);
    repaint();
}

void PanelAjustes::resized() {
    desde_.setBounds(193, 45, 52, 28);
    hasta_.setBounds(291, 45, 52, 28);
    swing_.setBounds(14, 104, 332, 20);
    humanizar_.setBounds(14, 155, 332, 20);
    variedad_.setBounds(74, 212, 272, 20);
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
    g.setColour(p.texto2);
    g.setFont(a.fuente(Fuente::Normal, 12.5f));
    g.drawText(tx("Desde"), 150, 45, 40, 28, juce::Justification::centredRight);
    g.drawText(tx("Hasta"), 248, 45, 40, 28, juce::Justification::centredRight);
    g.drawText(tx("entre las 3 opciones"), 180, 192, 163, 20, juce::Justification::centredRight);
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

// ==================================================================== Contenido

Contenido::Contenido(Editor& e) : editor_(e), config_(BotonIcono::Icono::Rueda, e.aspecto) {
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
    generar_.setTooltip(tx("Crea 3 opciones nuevas (nunca repiten una del historial)"));
    config_.onClick = [this] { abrirConfiguracion(); };
    config_.setTooltip(tx("Configuración"));

    for (auto* c : std::initializer_list<juce::Component*>{&estilo_, &tonalidad_, &escala_, &ajustes_, &generar_, &config_})
        addAndMakeVisible(c);
    for (int i = 0; i < kOpciones; ++i) {
        filas_[static_cast<size_t>(i)] = std::make_unique<FilaOpcion>(editor_, i);
        addAndMakeVisible(*filas_[static_cast<size_t>(i)]);
    }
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
    for (auto& f : filas_) f->repaint();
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

    const int arriba = 92 + 32, abajo = kAlto - 26 - 12, sep = 10;
    const int alto = (abajo - arriba - sep * (kOpciones - 1)) / kOpciones;
    for (int i = 0; i < kOpciones; ++i) filas_[static_cast<size_t>(i)]->setBounds(16, arriba + i * (alto + sep), kAncho - 32, alto);

    if (velo_) velo_->setBounds(getLocalBounds());
    if (panelAjustes_) panelAjustes_->setBounds(ajustes_.getRight() - 360 + 50, 92 + 4, 360, 270);
    if (panelConfig_) panelConfig_->setBounds((kAncho - 440) / 2, (kAlto - 340) / 2, 440, 340);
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
    g.drawText(tx("3 opciones · 8 compases · solo acordes"), 18, 96, 400, 26, juce::Justification::centredLeft);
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
    g.drawText(aviso.empty() ? tx("Ninguna opción repite una progresión del historial") : utf8(aviso), 18, kAlto - 26, 420, 26,
               juce::Justification::centredLeft);
    g.drawText(tx("Arrastra una opción al Piano Roll o a la Playlist"), kAncho - 30 - 380, kAlto - 26, 380, 26,
               juce::Justification::centredRight);
}

void Contenido::paintOverChildren(juce::Graphics& g) {
    PMIDI_AMBITO("Contenido::paintOver");
    // Flecha del botón «Ajustes» y chispa del botón «Generar» (encima de los botones).
    if (panelConfig_) return;  // con la configuración abierta, el velo tapa los botones
    const auto& p = editor_.aspecto.p();
    const auto b = ajustes_.getBounds().toFloat();
    juce::Path f;
    const float s = panelAjustes_ ? -1.0f : 1.0f;  // apunta hacia arriba con el panel abierto
    f.startNewSubPath(b.getRight() - 20, b.getCentreY() - 2 * s);
    f.lineTo(b.getRight() - 16, b.getCentreY() + 2 * s);
    f.lineTo(b.getRight() - 12, b.getCentreY() - 2 * s);
    g.setColour(p.texto);
    g.strokePath(f, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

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

void Contenido::cerrarPaneles() {
    panelAjustes_.reset();
    panelConfig_.reset();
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
    if (!proc.hayOpciones()) proc.generar();  // al abrir por primera vez ya hay 3 opciones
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
}

void Editor::timerCallback() {
    PMIDI_AMBITO("timer");
    const double bpm = proc.bpmAnfitrion();
    if (std::abs(bpm - bpmMostrado_) > 1e-3) {
        bpmMostrado_ = bpm;
        contenido_.repaint(0, 0, 300, 42);
    }
}

juce::String Editor::caracter(int opcion) const {
    const auto& o = proc.resultado().opciones[static_cast<size_t>(opcion)];
    if (o.ritmo == "amplio") return tx("Amplia");
    return medir(o).golpesPorCompas >= 2.6 ? tx("Movida") : tx("Rítmica");
}

juce::String Editor::detalle(int opcion) const {
    const auto& o = proc.resultado().opciones[static_cast<size_t>(opcion)];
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
