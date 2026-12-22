#include "reglas.h"

#include <charconv>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "nlohmann/json.hpp"

namespace pmidi {

namespace {

using json = nlohmann::json;

Pesos pesos(const json& j) {
    Pesos p;
    if (j.is_object())
        for (const auto& [k, v] : j.items()) p[k] = v.get<double>();
    return p;
}

// Número con punto decimal, sin depender del idioma del sistema (FL en español usaría la coma).
double numero(const std::string& s) {
    double v = 0;
    std::from_chars(s.data(), s.data() + s.size(), v);
    return v;
}

std::string unir(const std::vector<std::string>& s, size_t n) {
    std::string out;
    for (size_t i = 0; i < n && i < s.size(); ++i) out += (i ? "|" : "") + s[i];
    return out;
}

}  // namespace

Reglas Reglas::cargarArchivo(const std::string& ruta) {
    std::ifstream f(ruta, std::ios::binary);
    if (!f) throw std::runtime_error("no se puede abrir " + ruta);
    std::stringstream ss;
    ss << f.rdbuf();
    return cargarTexto(ss.str());
}

Reglas Reglas::cargarTexto(const std::string& texto) {
    const json j = json::parse(texto);
    if (j.value("version", 0) != 2) throw std::runtime_error("reglas: se esperaba la versión 2");
    Reglas r;

    const auto& a = j.at("ajustes");
    for (const auto& [k, v] : a.at("peso_acordes_distintos").items()) r.ajustes.peso_acordes_distintos[std::stoi(k)] = v.get<double>();
    r.ajustes.peso_variacion = pesos(a.at("peso_variacion"));
    r.ajustes.factor_dos_acordes = a.value("factor_dos_acordes", 1.9);
    r.ajustes.max_pct_dos_acordes = a.value("max_pct_dos_acordes", 60.0);
    r.ajustes.partir_factor = a.value("partir_factor", 0.8);
    r.ajustes.peso_simples = a.value("peso_simples", 0.5);
    r.ajustes.prob_inversion_A2 = a.value("prob_inversion_A2", 0.4);
    r.ajustes.max_tiempos_acorde = a.value("max_tiempos_acorde", 8);
    r.ajustes.grave_minimo = a.value("grave_minimo", 50);
    if (a.contains("puntuacion")) {
        const auto& p = a.at("puntuacion");
        if (p.contains("pesos")) r.ajustes.peso_puntuacion = pesos(p.at("pesos"));
        if (p.contains("acordes_distintos")) {
            r.ajustes.punto_acordes_distintos.clear();
            for (const auto& [k, v] : p.at("acordes_distintos").items())
                r.ajustes.punto_acordes_distintos[std::stoi(k)] = v.get<double>();
        }
        if (p.contains("diversidad")) r.ajustes.diversidad = pesos(p.at("diversidad"));
        r.ajustes.color_extra = p.value("color_extra", 10.0);
        r.ajustes.golpes_min = p.value("golpes_min", 1.5);
        r.ajustes.golpes_max = p.value("golpes_max", 3.0);
        r.ajustes.parecido_max = p.value("parecido_max", 0.7);
    }

    for (const auto& [id, e] : j.at("estilos").items()) {
        Estilo s;
        s.id = id;
        s.nombre = e.value("nombre", id);
        s.proyectos = e.value("proyectos", 0);
        s.bpm_p25 = e.at("bpm").value("p25", 120.0);
        s.bpm_mediana = e.at("bpm").value("mediana", 140.0);
        s.bpm_p75 = e.at("bpm").value("p75", 160.0);
        s.inicio = pesos(e.at("inicio"));
        for (const auto& [g, t] : e.at("transiciones").items()) s.transiciones[g] = pesos(t);
        for (const auto& [g, t] : e.at("tipo_por_grado").items()) s.tipo_por_grado[g] = pesos(t);
        for (const auto& x : e.at("excluir")) s.excluir.insert(x.get<std::string>());
        s.formas = pesos(e.at("formas"));
        s.variaciones = pesos(e.at("variaciones"));
        s.cambios_otro_grado = pesos(e.at("cambios_otro_grado"));
        s.cambios_compas_8 = pesos(e.at("cambios_compas_8"));
        s.pct_dos_acordes = e.value("pct_dos_acordes", 25.0);
        const auto& ri = e.at("ritmo");
        for (size_t i = 0; i < 16; ++i) s.pos16[i] = ri.at("pos16").at(i).get<double>();
        for (const auto& [k, v] : ri.at("duracion_negras").items()) s.duracion_negras[numero(k)] = v.get<double>();
        s.golpes_mediana = ri.value("golpes_mediana", 1.0);
        const auto& vo = e.at("voicing");
        for (const auto& [k, v] : vo.at("notas_distintas").items()) s.notas_voicing[std::stoi(k)] = v.get<double>();
        s.abertura = vo.value("abertura", 17.0);
        s.grave = vo.value("grave", 50.0);
        s.doblaje = vo.value("doblaje", 0.5);
        r.estilos[id] = std::move(s);
    }

    for (const auto& c : j.at("ciclos_pp")) {
        const auto seq = c.get<std::vector<std::string>>();
        for (size_t n = 1; n <= seq.size() && n <= 8; ++n) r.prefijos_pp_.insert(unir(seq, n));
    }
    return r;
}

const Estilo& Reglas::estilo(const std::string& id) const {
    const auto it = estilos.find(id);
    if (it == estilos.end()) throw std::invalid_argument("estilo desconocido: " + id);
    return it->second;
}

bool Reglas::copiaDePP(const std::vector<std::string>& secuencia) const {
    return prefijos_pp_.count(unir(secuencia, secuencia.size())) > 0;
}

}  // namespace pmidi
