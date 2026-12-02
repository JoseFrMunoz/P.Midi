// pmidi-cli: genera las 5 opciones de P.Midi sin FL y las guarda como .mid,
// con un informe que compara cada melodía con su perfil.
//
// Ejemplo:
//   pmidi-cli --estilo trap --productor metro_boomin --tonica C --escala auto \
//             --bpm 140 --variedad 50 --semilla 7 --salida salida/

#include <algorithm>
#include <cmath>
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
#include "../motor/teoria.h"

namespace fs = std::filesystem;
using namespace pmidi;

namespace {

void ayuda() {
    std::cout <<
        "Uso: pmidi-cli [opciones]\n"
        "  --reglas RUTA        archivo de reglas (por defecto reglas/pmidi_reglas.json)\n"
        "  --estilo ID          trap, drill, boom_bap, jazz_rap, rnb, neo_soul, soul_clasico, blues o ninguno\n"
        "  --productor ID       metro_boomin, southside o ninguno\n"
        "  --tonica NOTA        C, C#, D... (por defecto C)\n"
        "  --escala ID          auto, menor_natural, menor_armonica, frigia, dorica, mayor, blues\n"
        "  --bpm N              tempo del proyecto (por defecto 140)\n"
        "  --octavas A-B        rango en notación de FL (C5 = Do central), p. ej. 5-6\n"
        "  --variedad N         0–100 (por defecto 50)\n"
        "  --swing N            % tipo MPC (50 = recto); por defecto el del perfil\n"
        "  --humanizar N        0–200 % del valor del perfil (por defecto 100)\n"
        "  --semilla N          misma semilla = mismo resultado\n"
        "  --historial RUTA     archivo de historial (lo lee y lo amplía)\n"
        "  --lote N             hace la media del informe sobre N generaciones\n"
        "  --salida DIR         carpeta donde guardar los .mid y el informe (por defecto salida/)\n";
}

std::string sinAcentos(std::string s) {
    const std::map<std::string, std::string> t = {{"á", "a"}, {"é", "e"}, {"í", "i"}, {"ó", "o"}, {"ú", "u"}, {"ñ", "n"}};
    for (const auto& [a, b] : t)
        for (size_t p; (p = s.find(a)) != std::string::npos;) s.replace(p, a.size(), b);
    std::string out;
    for (char c : s) {
        if (std::isalnum(static_cast<unsigned char>(c))) out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        else if (!out.empty() && out.back() != '_') out += '_';
    }
    while (!out.empty() && out.back() == '_') out.pop_back();
    return out;
}

std::string f1(double x) {
    std::ostringstream s;
    s << std::fixed << std::setprecision(1) << x;
    return s.str();
}

std::string alias(const std::string& p) {
    if (p == "metro") return "metro_boomin";
    if (p == "boombap") return "boom_bap";
    if (p == "soul") return "soul_clasico";
    if (p == "neosoul") return "neo_soul";
    if (p == "jazzrap") return "jazz_rap";
    return p;
}

}  // namespace

int main(int argc, char** argv) {
    std::map<std::string, std::string> a = {
        {"reglas", "reglas/pmidi_reglas.json"}, {"estilo", "trap"}, {"productor", "ninguno"}, {"tonica", "C"},
        {"escala", "auto"}, {"bpm", "140"}, {"variedad", "50"}, {"semilla", "1"}, {"salida", "salida"}};
    for (int i = 1; i < argc; ++i) {
        std::string k = argv[i];
        if (k == "-h" || k == "--ayuda" || k == "--help") {
            ayuda();
            return 0;
        }
        if (k.rfind("--", 0) != 0 || i + 1 >= argc) {
            std::cerr << "Opción no válida: " << k << "\n";
            ayuda();
            return 2;
        }
        a[k.substr(2)] = argv[++i];
    }

    try {
        const Reglas reglas = Reglas::cargarArchivo(a["reglas"]);
        Peticion p;
        p.estilo = alias(a["estilo"]);
        p.productor = alias(a["productor"]);
        p.tonica = tonicaDesdeTexto(a["tonica"]);
        if (p.tonica < 0) throw std::invalid_argument("Tónica no válida: " + a["tonica"]);
        p.escala = a["escala"];
        p.bpm = std::stod(a["bpm"]);
        p.variedad = std::stod(a["variedad"]) / 100.0;
        p.semilla = std::stoull(a["semilla"]);
        if (a.count("swing")) p.swing = std::stod(a["swing"]);
        if (a.count("humanizar")) p.humanizar = std::stod(a["humanizar"]) / 100.0;
        if (a.count("octavas")) {
            const auto& o = a["octavas"];
            const auto g = o.find('-');
            if (g == std::string::npos) throw std::invalid_argument("--octavas va como 5-6");
            p.nota_min = 12 * std::stoi(o.substr(0, g));
            p.nota_max = 12 * std::stoi(o.substr(g + 1)) + 11;
        }

        Historial hist;
        const bool conHistorial = a.count("historial") > 0;
        if (conHistorial) hist.cargar(a["historial"]);

        const Generador gen(reglas);
        const Resultado res = gen.generar(p, conHistorial ? &hist : nullptr);
        const int lote = a.count("lote") ? std::max(1, std::stoi(a["lote"])) : 1;
        if (conHistorial) hist.guardar(a["historial"]);

        fs::create_directories(a["salida"]);
        const std::string tonalidad = nombreNota(p.tonica);
        std::ostringstream inf;
        inf << "# P.Midi: " << res.perfil.nombre << " en " << tonalidad << "\n\n";
        inf << "- Filtros: estilo `" << p.estilo << "`, productor `" << p.productor << "`, escala `" << p.escala
            << "`, " << f1(p.bpm) << " BPM, variedad " << f1(100 * p.variedad) << " %, semilla " << p.semilla << ".\n";
        inf << "- Perfil: " << res.perfil.fuente << ".\n";
        if (!res.aviso.empty()) inf << "- **Aviso:** " << res.aviso << "\n";
        inf << "\n## Opciones\n\n";
        inf << "| # | Carácter | Escala | Progresión (compases 1–4) | Acordes | Bucle | Forma | Notas/compás | % acorde | % acorde en pulso | % ráfaga | Rango | Registro |\n";
        inf << "|---|---|---|---|---|---|---|---|---|---|---|---|---|\n";

        std::vector<Metricas> ms;
        for (size_t i = 0; i < res.opciones.size(); ++i) {
            const Melodia& m = res.opciones[i];
            const Metricas x = medir(m, reglas);
            ms.push_back(x);
            std::string prog;
            for (size_t c = 0; c < 4 && c < m.acordes.size(); ++c) prog += (c ? " – " : "") + m.acordes[c];
            std::string forma;
            for (const auto& b : m.forma) forma += (forma.empty() ? "" : " ") + b;
            inf << "| " << i + 1 << " | " << m.caracter << " | " << reglas.escala(m.escala).nombre << " | " << prog << " | "
                << m.tipoAcorde << " · " << m.voicing << " · " << m.ritmoAcordes << " | " << m.bucle << " | " << forma << " | " << f1(x.notasPorCompas) << " | " << f1(x.pctAcorde) << " | "
                << f1(x.pctAcordePulso) << " | " << f1(x.pctRafaga) << " | " << x.rango << " | " << nombreNotaFL(x.registroMediana)
                << " |\n";

            const std::string nombre = "opcion" + std::to_string(i + 1) + "_" + sinAcentos(m.caracter) + ".mid";
            const std::string pista = "P.Midi - " + res.perfil.nombre + " - " + tonalidad + " - " + m.caracter;
            if (!escribirMidi((fs::path(a["salida"]) / nombre).string(), m, p.bpm, pista))
                throw std::runtime_error("No se pudo escribir " + nombre);
        }

        // Con --lote N, la media se hace sobre N generaciones (semillas seguidas, tonalidad al azar).
        for (int g = 1; g < lote; ++g) {
            Peticion q = p;
            q.semilla = p.semilla + static_cast<uint64_t>(g);
            q.tonica = static_cast<int>((p.tonica + g * 7) % 12);
            for (const auto& m : gen.generar(q).opciones) ms.push_back(medir(m, reglas));
        }
        if (lote > 1) inf << "\nMedia sobre " << lote << " generaciones (" << ms.size() << " melodías).\n";

        // Comparación media con el perfil.
        const Perfil& P = res.perfil;
        const double nm = static_cast<double>(ms.size());
        Metricas media;
        std::map<std::string, double> grados, interv;
        double rangoMedio = 0, registroMedio = 0;
        for (const auto& x : ms) {
            media.notasPorCompas += x.notasPorCompas / nm;
            media.pctAcorde += x.pctAcorde / nm;
            media.pctRafaga += x.pctRafaga / nm;
            rangoMedio += x.rango / nm;
            registroMedio += x.registroMediana / nm;
            for (const auto& [k, v] : x.grados) grados[k] += v / nm;
            for (const auto& [k, v] : x.intervalos) interv[k] += v / nm;
        }
        inf << "\n## Media de las 5 frente al perfil\n\n| Cifra | P.Midi | Perfil |\n|---|---|---|\n";
        inf << "| Notas de esqueleto por compás | " << f1(media.notasPorCompas) << " | " << P.npc_def << " (" << P.npc_min
            << "–" << P.npc_max << ") |\n";
        inf << "| % notas del acorde | " << f1(media.pctAcorde) << " | " << f1(P.notas_acorde_pct) << " |\n";
        inf << "| % notas con ráfaga | " << f1(media.pctRafaga) << " | " << f1(100 * P.rafaga.prob) << " |\n";
        inf << "| Rango (semitonos) | " << f1(rangoMedio) << " | " << P.registro_rango << " |\n";
        inf << "| Registro (mediana) | " << nombreNotaFL(static_cast<int>(std::lround(registroMedio))) << " | " << nombreNotaFL(P.registro_centro) << " |\n";

        inf << "\n**Grados (% de notas del esqueleto)**\n\n| Grado | P.Midi | Perfil |\n|---|---|---|\n";
        for (const auto& [k, v] : grados) {
            const auto it = P.grados.find(k);
            inf << "| " << k << " | " << f1(v) << " | " << (it == P.grados.end() ? "—" : f1(100 * it->second)) << " |\n";
        }
        inf << "\n**Intervalos del esqueleto (%)**\n\n| Intervalo | P.Midi | Perfil |\n|---|---|---|\n";
        const auto ip = categoriasPerfil(P);
        for (const auto& k : {"repetir", "1-2 st", "3-4 st", "5 y 7 st", "otros saltos", "octava o más"}) {
            const auto it = interv.find(k);
            const auto jt = ip.find(k);
            inf << "| " << k << " | " << f1(it == interv.end() ? 0 : it->second) << " | " << f1(jt == ip.end() ? 0 : jt->second) << " |\n";
        }
        inf << "\nLos grados del perfil son por duración (análisis) y los de P.Midi por número de notas: la comparación es orientativa.\n";

        std::ofstream(fs::path(a["salida"]) / "informe.md") << inf.str();
        std::cout << "Generadas " << res.opciones.size() << " opciones en " << a["salida"] << "\n";
        if (!res.aviso.empty()) std::cout << "Aviso: " << res.aviso << "\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
