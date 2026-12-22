// pmidi-cli: genera las 3 opciones de P.Midi sin FL y las guarda como .mid (con el tempo dentro), con un
// caso.json para la página de escucha y un informe que compara cada opción con el perfil del estilo.
//
// Ejemplo:
//   pmidi-cli --estilo trap --tonica A --bpm 140 --semilla 41 --salida salida/

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

#include "../motor/generador.h"
#include "../motor/historial.h"
#include "../motor/informe.h"
#include "../motor/midi.h"
#include "../motor/puntuacion.h"
#include "../motor/teoria.h"
#include "nlohmann/json.hpp"

namespace fs = std::filesystem;
using namespace pmidi;

namespace {

void ayuda() {
    std::cout <<
        "Uso: pmidi-cli [opciones]\n"
        "  --reglas RUTA     archivo de reglas (por defecto reglas/pmidi_reglas.json)\n"
        "  --estilo ID       trap, rage_synth o piano_emocional (por defecto trap)\n"
        "  --tonica NOTA     C, C#, Db... o 0–11 (por defecto C); escala menor natural\n"
        "  --bpm N           tempo del proyecto (por defecto 140)\n"
        "  --semilla N       misma semilla = mismo resultado (por defecto 1)\n"
        "  --historial RUTA  archivo de historial (lo lee y lo amplía)\n"
        "  --lote N          media del informe sobre N generaciones (no guarda MIDI)\n"
        "  --busqueda SEG    busca durante SEG segundos y guarda las 10 mejores (como «Generar» en el plugin)\n"
        "  --candidatas N    con --busqueda 0: busca entre exactamente N candidatas (resultado repetible)\n"
        "  --salida DIR      carpeta de los .mid, caso.json e informe.txt (por defecto salida/)\n";
}

const Reglas*& reglasPtr() {
    static const Reglas* r = nullptr;
    return r;
}
const Reglas& reglasActuales() { return *reglasPtr(); }

std::string conDecimales(double x, int n = 1) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(n) << x;
    return s.str();
}

std::string textoAcorde(const Acorde& a) { return simbolo(a.grado, a.tipo) + " (" + std::to_string(a.duracion) + "t)"; }

std::string informeOpcion(int i, const Opcion& o) {
    const auto m = medir(o);
    std::ostringstream s;
    const auto pt = puntuar(o, reglasActuales());
    s << "Opción " << i + 1 << " (ritmo " << o.ritmo << ") · puntuación " << conDecimales(pt.total) << " (armonía "
      << conDecimales(pt.armonia, 2) << ", riqueza " << conDecimales(pt.riqueza, 2) << ", ritmo " << conDecimales(pt.ritmo, 2)
      << ", voces " << conDecimales(pt.voces, 2) << ", estructura " << conDecimales(pt.estructura, 2) << ", equilibrio "
      << conDecimales(pt.equilibrio, 2) << ")\n  ";
    for (size_t k = 0; k < o.acordes.size(); ++k) {
        s << (k == 0 ? "" : o.acordes[k].inicio == 16 ? "  ‖  " : " – ") << textoAcorde(o.acordes[k]);
    }
    s << "\n  forma " << o.forma << ", A′: " << o.variacion << "\n"
      << "  acordes distintos en 1–4: " << m.distintosEnA << " · compases partidos: " << m.compasesPartidos
      << " · compases de 5–8 iguales a 1–4: " << m.compasesIgualesEnA2 << "/4 · acorde más largo: " << m.maxTiemposAcorde << "t\n"
      << "  golpes por compás: " << conDecimales(m.golpesPorCompas) << " · notas por acorde: " << conDecimales(m.notasPorAcorde)
      << " · acordes con 7.ª o más: " << conDecimales(m.pctColor, 0) << " %\n"
      << "  registro: " << m.grave << "–" << m.agudo << " · notas fuera de la escala: " << m.notasFueraDeEscala << "\n";
    return s.str();
}

nlohmann::json caso(const Peticion& p, const Resultado& r) {
    nlohmann::json ops = nlohmann::json::array();
    for (size_t i = 0; i < r.opciones.size(); ++i) {
        const auto& o = r.opciones[i];
        nlohmann::json acordes = nlohmann::json::array(), notas = nlohmann::json::array();
        for (const auto& a : o.acordes) acordes.push_back(textoAcorde(a));
        for (const auto& n : o.notas)
            notas.push_back({static_cast<double>(n.inicio) / kPPQ, static_cast<double>(n.duracion) / kPPQ, n.altura,
                             n.velocity, static_cast<int>(n.capa)});
        ops.push_back({{"archivo", "opcion" + std::to_string(i + 1) + ".mid"},
                       {"receta", {o.ritmo == "amplio" ? "amplio" : "bloque"}},
                       {"recursos", {"forma " + o.forma, "A′: " + o.variacion}},
                       {"acordes", acordes},
                       {"notas", notas}});
    }
    return {{"estilo", p.estilo}, {"tonalidad", nombreNota(p.tonica) + " menor"}, {"bpm", p.bpm},
            {"semilla", p.semilla}, {"opciones", ops}};
}

}  // namespace

int main(int argc, char** argv) {
    std::map<std::string, std::string> arg;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "-h" || a == "--ayuda" || a == "--help") {
            ayuda();
            return 0;
        }
        if (a.rfind("--", 0) != 0 || i + 1 >= argc) {
            std::cerr << "Opción no válida: " << a << "\n";
            ayuda();
            return 2;
        }
        arg[a.substr(2)] = argv[++i];
    }
    auto valor = [&](const std::string& k, const std::string& def) { return arg.count(k) ? arg[k] : def; };

    try {
        const Reglas reglas = Reglas::cargarArchivo(valor("reglas", "reglas/pmidi_reglas.json"));
        reglasPtr() = &reglas;
        Peticion p;
        p.estilo = valor("estilo", "trap");
        p.tonica = notaDesdeTexto(valor("tonica", "C"));
        if (p.tonica < 0) throw std::invalid_argument("tónica no válida: " + valor("tonica", ""));
        p.bpm = std::stod(valor("bpm", "140"));
        p.semilla = std::stoull(valor("semilla", "1"));
        Generador gen(reglas);

        Historial hist;
        const std::string rutaHist = valor("historial", "");
        if (!rutaHist.empty()) hist.cargar(rutaHist);
        Historial* h = rutaHist.empty() ? nullptr : &hist;

        if (arg.count("lote")) {
            const int n = std::stoi(arg["lote"]);
            double distintos = 0, partidos = 0, iguales = 0, golpes = 0, color = 0, puntos = 0;
            int fuera = 0, total = 0;
            for (int i = 0; i < n; ++i) {
                Peticion q = p;
                q.semilla = p.semilla + static_cast<uint64_t>(i);
                Resultado res;
                if (arg.count("busqueda")) {
                    Busqueda b;
                    b.segundos = std::stod(arg["busqueda"]);
                    if (arg.count("candidatas")) b.minimo = std::stoi(arg["candidatas"]);
                    b.cuantas = kOpciones;
                    res = gen.buscar(q, b, h);
                    if (h) for (const auto& o : res.opciones) h->anadir(o.huella);
                } else {
                    res = gen.generar(q, h);
                }
                for (const auto& o : res.opciones) {
                    const auto m = medir(o);
                    puntos += puntuar(o, reglas).total;
                    distintos += m.distintosEnA;
                    partidos += m.compasesPartidos;
                    iguales += m.compasesIgualesEnA2;
                    golpes += m.golpesPorCompas;
                    color += m.pctColor;
                    fuera += m.notasFueraDeEscala;
                    ++total;
                }
            }
            std::cout << "Lote de " << n << " generaciones (" << total << " opciones), estilo " << p.estilo << "\n"
                      << "  acordes distintos en 1–4: " << conDecimales(distintos / total, 2) << "\n"
                      << "  compases partidos: " << conDecimales(partidos / total, 2) << "\n"
                      << "  compases de 5–8 iguales a 1–4: " << conDecimales(iguales / total, 2) << "/4\n"
                      << "  golpes por compás: " << conDecimales(golpes / total, 2) << "\n"
                      << "  acordes con 7.ª o más: " << conDecimales(color / total, 1) << " %\n"
                      << "  notas fuera de la escala: " << fuera << "\n"
                      << "  puntuación media: " << conDecimales(puntos / total, 1) << "\n";
        } else {
            Resultado r;
            if (arg.count("busqueda")) {
                Busqueda b;
                b.segundos = std::stod(arg["busqueda"]);
                if (arg.count("candidatas")) b.minimo = std::stoi(arg["candidatas"]);
                r = gen.buscar(p, b, h);
                if (h) for (const auto& o : r.opciones) h->anadir(o.huella);
                std::cout << "Búsqueda: " << r.candidatas << " candidatas\n";
            } else {
                r = gen.generar(p, h);
            }
            const fs::path salida = valor("salida", "salida");
            fs::create_directories(salida);
            std::ostringstream inf;
            inf << reglas.estilo(p.estilo).nombre << " en " << nombreNota(p.tonica) << " menor, " << p.bpm
                << " BPM, semilla " << p.semilla << "\n\n";
            for (size_t i = 0; i < r.opciones.size(); ++i) {
                const auto nombre = "opcion" + std::to_string(i + 1) + ".mid";
                if (!escribirMidi((salida / nombre).string(), r.opciones[i], p.bpm,
                                  "P.Midi " + p.estilo + " opción " + std::to_string(i + 1)))
                    throw std::runtime_error("no se puede escribir " + nombre);
                inf << informeOpcion(static_cast<int>(i), r.opciones[i]) << "\n";
            }
            if (!r.aviso.empty()) inf << "Aviso: " << r.aviso << "\n";
            std::ofstream(salida / "caso.json") << caso(p, r).dump();
            std::ofstream(salida / "informe.txt") << inf.str();
            std::cout << inf.str();
        }
        if (h) hist.guardar(rutaHist);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
