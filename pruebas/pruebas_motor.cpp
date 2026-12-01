// Pruebas del motor de P.Midi (parte 1).
#include <catch2/catch_test_macros.hpp>

#include <set>

#include "generador.h"
#include "historial.h"
#include "informe.h"
#include "midi.h"
#include "teoria.h"

using namespace pmidi;

namespace {

const Reglas& reglas() {
    static const Reglas r = Reglas::cargarArchivo(PMIDI_REGLAS);
    return r;
}

Peticion peticion(const std::string& estilo, const std::string& productor, uint64_t semilla) {
    Peticion p;
    p.estilo = estilo;
    p.productor = productor;
    p.semilla = semilla;
    p.tonica = static_cast<int>(semilla % 12);
    p.bpm = 140;
    return p;
}

std::vector<std::pair<std::string, std::string>> combinaciones() {
    std::vector<std::pair<std::string, std::string>> c;
    for (const auto& [e, _] : reglas().estilos) {
        c.push_back({e, "ninguno"});
        for (const auto& [p, __] : reglas().productores) c.push_back({e, p});
    }
    for (const auto& [p, _] : reglas().productores) c.push_back({"ninguno", p});
    return c;
}

}  // namespace

TEST_CASE("Las reglas cargan los 8 estilos y los 2 productores") {
    REQUIRE(reglas().estilos.size() == 8);
    REQUIRE(reglas().productores.size() == 2);
    REQUIRE(reglas().caracteres.size() == kOpciones);
}

TEST_CASE("Siempre 5 opciones de 8 compases, monofónicas y sin notas fuera de los 8 compases") {
    for (const auto& [e, p] : combinaciones()) {
        for (uint64_t s = 1; s <= 3; ++s) {
            const auto r = Generador(reglas()).generar(peticion(e, p, s));
            REQUIRE(r.opciones.size() == kOpciones);
            for (const auto& m : r.opciones) {
                REQUIRE(m.notas.size() >= 6);
                std::set<int> compases;
                for (size_t i = 0; i < m.notas.size(); ++i) {
                    const auto& n = m.notas[i];
                    REQUIRE(n.inicio >= 0);
                    REQUIRE(n.duracion > 0);
                    REQUIRE(n.inicio + n.duracion <= kCompases * kCompas);
                    REQUIRE(n.velocity >= 1);
                    REQUIRE(n.velocity <= 127);
                    if (i + 1 < m.notas.size()) REQUIRE(n.inicio + n.duracion <= m.notas[i + 1].inicio);
                    compases.insert(n.inicio / kCompas);
                }
                // La melodía ocupa los 8 compases (empieza en el 1 y llega al 7 u 8).
                REQUIRE(*compases.begin() == 0);
                REQUIRE(*compases.rbegin() >= 6);
            }
        }
    }
}

TEST_CASE("Las notas respetan el rango de octavas del usuario") {
    Peticion p = peticion("trap", "ninguno", 5);
    p.nota_min = 60;  // C5 en FL
    p.nota_max = 83;  // B6
    for (uint64_t s = 1; s <= 20; ++s) {
        p.semilla = s;
        for (const auto& m : Generador(reglas()).generar(p).opciones)
            for (const auto& n : m.notas) {
                REQUIRE(n.altura >= 59);  // la apoyatura puede bajar un semitono desde la nota más grave
                REQUIRE(n.altura <= 83);
            }
    }
}

TEST_CASE("Misma semilla, mismo resultado") {
    const auto a = Generador(reglas()).generar(peticion("trap", "southside", 42));
    const auto b = Generador(reglas()).generar(peticion("trap", "southside", 42));
    for (size_t i = 0; i < kOpciones; ++i) {
        REQUIRE(a.opciones[i].notas.size() == b.opciones[i].notas.size());
        REQUIRE(midiBytes(a.opciones[i], 140, "x") == midiBytes(b.opciones[i], 140, "x"));
    }
    const auto c = Generador(reglas()).generar(peticion("trap", "southside", 43));
    REQUIRE(midiBytes(a.opciones[0], 140, "x") != midiBytes(c.opciones[0], 140, "x"));
}

TEST_CASE("Las notas del acorde quedan cerca del objetivo del perfil") {
    for (const std::string e : {"trap", "soul_clasico", "rnb"}) {
        const Perfil P = reglas().resolver(e, "ninguno");
        double suma = 0;
        int n = 0;
        for (uint64_t s = 1; s <= 30; ++s)
            for (const auto& m : Generador(reglas()).generar(peticion(e, "ninguno", s)).opciones) {
                suma += medir(m, reglas()).pctAcorde;
                ++n;
            }
        const double media = suma / n;
        INFO(e << ": " << media << " % frente a " << P.notas_acorde_pct << " %");
        REQUIRE(media > P.notas_acorde_pct - 15);
        REQUIRE(media < P.notas_acorde_pct + 20);
    }
}

TEST_CASE("Sin huellas repetidas en 1000 generaciones con historial") {
    Historial h;
    std::set<std::string> claves;
    Peticion p = peticion("trap", "ninguno", 1);
    for (uint64_t g = 0; g < 1000; ++g) {
        p.semilla = 1000 + g;
        p.tonica = 0;  // misma tonalidad siempre: el caso más difícil
        for (const auto& m : Generador(reglas()).generar(p, &h).opciones) REQUIRE(claves.insert(m.huella.clave()).second);
    }
    REQUIRE(h.tam() == 5000);
}

TEST_CASE("El historial descarta melodías casi iguales") {
    Historial h;
    const auto r = Generador(reglas()).generar(peticion("trap", "ninguno", 9), &h);
    Huella casi = r.opciones[0].huella;
    casi.tonica = (casi.tonica + 5) % 12;  // otra tonalidad, mismo ritmo e intervalos
    REQUIRE(h.contiene(casi));
}

TEST_CASE("Estilo + productor: grados e intervalos del productor, ritmo del estilo") {
    const Perfil p = reglas().resolver("soul_clasico", "southside");
    const Perfil s = reglas().resolver("ninguno", "southside");
    const Perfil e = reglas().resolver("soul_clasico", "ninguno");
    REQUIRE(p.grados == s.grados);
    REQUIRE(p.intervalos == s.intervalos);
    REQUIRE(p.rafaga.prob == s.rafaga.prob);
    REQUIRE(p.pos16 == e.pos16);
    REQUIRE(p.npc_def == e.npc_def);
    REQUIRE(p.tempo_min == e.tempo_min);
    REQUIRE(p.escalas == e.escalas);
    REQUIRE_THROWS(reglas().resolver("ninguno", "ninguno"));
}

TEST_CASE("Cifrado romano") {
    const Acorde a = leerAcorde("bVImaj7");
    REQUIRE(a.raiz == 8);
    REQUIRE(a.notas == std::vector<int>{0, 4, 7, 11});
    const Acorde b = leerAcorde("iv7");
    REQUIRE(b.raiz == 5);
    REQUIRE(b.notas == std::vector<int>{0, 3, 7, 10});
    REQUIRE(tonicaDesdeTexto("F#") == 6);
    REQUIRE(tonicaDesdeTexto("Bb") == 10);
    REQUIRE(nombreNotaFL(60) == "C5");
}
