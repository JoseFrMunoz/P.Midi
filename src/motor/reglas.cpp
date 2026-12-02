#include "reglas.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "nlohmann/json.hpp"

namespace pmidi {

using json = nlohmann::json;

namespace {

std::map<std::string, double> mapaTexto(const json& j) {
    std::map<std::string, double> m;
    if (j.is_object())
        for (auto it = j.begin(); it != j.end(); ++it) m[it.key()] = it.value().get<double>();
    return m;
}

std::map<int, double> mapaEntero(const json& j) {
    std::map<int, double> m;
    if (j.is_object())
        for (auto it = j.begin(); it != j.end(); ++it) m[std::stoi(it.key())] = it.value().get<double>();
    return m;
}

Perfil leerPerfil(const std::string& id, const json& j) {
    Perfil p;
    p.id = id;
    p.nombre = j.value("nombre", id);
    p.tipo = j.value("tipo", "estilo");
    p.fuente = j.value("fuente", "");

    const auto& t = j.at("tempo");
    p.tempo_min = t.value("min", 60.0);
    p.tempo_max = t.value("max", 180.0);
    p.medio_tiempo = t.value("medio_tiempo", false);

    p.escalas = mapaTexto(j.at("escalas"));

    const auto& g = j.at("grados");
    p.grados = mapaTexto(g.at("por_paso"));
    p.colores = mapaTexto(g.value("colores", json::object()));
    p.inicio_frase = mapaTexto(g.value("inicio_frase", json::object()));
    p.fin_frase = mapaTexto(g.value("fin_frase", json::object()));

    if (j.contains("transiciones"))
        for (auto it = j["transiciones"].begin(); it != j["transiciones"].end(); ++it)
            p.transiciones[it.key()] = mapaTexto(it.value());

    p.intervalos = mapaEntero(j.at("intervalos"));

    const auto& r = j.at("ritmo");
    p.modo_ritmo = r.value("modo", "libre");
    const auto& pos = r.at("ataque_pos16");
    for (size_t i = 0; i < 16 && i < pos.size(); ++i) p.pos16[i] = pos[i].get<double>();
    p.ioi = mapaEntero(r.at("ioi"));
    const auto& n = r.at("notas_por_compas");
    p.npc_min = n.value("min", 3);
    p.npc_def = n.value("defecto", 4);
    p.npc_max = n.value("max", 6);
    p.legato = r.value("legato", 0.9);
    p.tresillos_pct = r.value("tresillos_pct", 0.0);
    p.compas_par = r.value("compas_par_densidad", 1.0);

    p.bucle = mapaEntero(j.at("bucle_melodico"));

    for (const auto& pr : j.at("progresiones")) {
        Progresion q;
        q.acordes = pr.at("acordes").get<std::vector<std::string>>();
        q.peso = pr.value("peso", 1.0);
        if (pr.contains("escalas")) q.escalas = pr["escalas"].get<std::vector<std::string>>();
        p.progresiones.push_back(q);
    }

    if (j.contains("formas"))
        for (auto it = j["formas"].begin(); it != j["formas"].end(); ++it)
            for (const auto& f : it.value()) {
                Forma fo;
                fo.bloques = f.at("forma").get<std::vector<std::string>>();
                fo.peso = f.value("peso", 1.0);
                p.formas[std::stoi(it.key())].push_back(fo);
            }

    const auto& a = j.at("adornos");
    const auto& ra = a.at("rafaga");
    p.rafaga.prob = ra.value("prob", 0.0);
    p.rafaga.largo = mapaEntero(ra.value("largo", json::object()));
    p.rafaga.ioi1 = ra.value("ioi1", 0.5);
    p.melisma = a.value("melisma", json::object()).value("prob", 0.0);
    p.apoyatura = a.value("apoyatura", json::object()).value("prob", 0.0);

    p.notas_acorde_pct = j.value("notas_acorde_pct", 65.0);
    p.registro_centro = j.at("registro").value("centro", 69);
    p.registro_rango = j.at("registro").value("rango", 17);

    const auto& h = j.at("humanizar");
    p.hum_ms = h.value("tiempo_ms", 10.0);
    p.hum_vel = h.value("velocity", 8.0);
    p.retraso_ms = h.value("retraso_ms", 0.0);

    p.swing_pct = j.at("swing").value("pct", 50.0);
    p.swing_rejilla = j.at("swing").value("rejilla", 16);

    const auto& v = j.at("velocity");
    p.vel_min = v.value("min", 70);
    p.vel_max = v.value("max", 110);
    p.vel_acento = v.value("acento", 10);

    p.extensiones = mapaTexto(j.value("extensiones", json::object()));
    if (p.extensiones.empty()) p.extensiones["triada"] = 1;
    if (j.contains("acordes")) {
        const auto& c = j["acordes"];
        p.acordes.ritmos = mapaTexto(c.value("ritmos", json::object()));
        p.acordes.voicings = mapaTexto(c.value("voicings", json::object()));
        p.acordes.notas_min = c.value("notas_min", 3);
        p.acordes.notas_max = c.value("notas_max", 4);
        p.acordes.reg_lo = c.at("registro").at(0).get<int>();
        p.acordes.reg_hi = c.at("registro").at(1).get<int>();
        p.acordes.vel_min = c.at("velocity").at(0).get<int>();
        p.acordes.vel_max = c.at("velocity").at(1).get<int>();
    }
    if (p.acordes.ritmos.empty()) p.acordes.ritmos["sostenido"] = 1;
    if (j.contains("complemento")) {
        const auto& c = j["complemento"];
        for (const auto& f : c.at("figuras")) p.complemento.figuras.push_back({f.at("ritmo").get<std::vector<int>>(), f.value("peso", 1.0)});
        p.complemento.inicio = mapaEntero(c.at("inicio"));
        p.complemento.paso_escala = c.value("paso_escala", 0.2);
        p.complemento.rango = c.value("rango", 14);
        p.complemento.vel_min = c.at("velocity").at(0).get<int>();
        p.complemento.vel_max = c.at("velocity").at(1).get<int>();
        p.complemento.legato = c.value("legato", 0.85);
        p.complemento.densidad = c.value("densidad", 0.6);
    }
    if (p.complemento.figuras.empty()) {
        p.complemento.figuras = {{{0, 240, 480, 720}, 1.0}, {{0, 480, 960}, 1.0}};
        p.complemento.inicio = {{0, 1.0}, {8, 1.0}};
    }
    p.arpegios = mapaTexto(j.value("arpegios_acorde", json::object()));
    if (p.arpegios.empty()) p.arpegios["arp8"] = 1;
    if (p.acordes.voicings.empty()) p.acordes.voicings["cerrado"] = 1;
    if (j.contains("revisar")) p.revisar = j["revisar"].get<std::vector<std::string>>();
    return p;
}

}  // namespace

Reglas Reglas::cargarTexto(const std::string& texto) {
    const json j = json::parse(texto);
    Reglas r;
    for (auto it = j.at("escalas").begin(); it != j.at("escalas").end(); ++it) {
        Escala e;
        e.id = it.key();
        e.nombre = it.value().value("nombre", it.key());
        e.notas = it.value().at("notas").get<std::vector<int>>();
        e.pasos = it.value().at("pasos").get<std::vector<std::string>>();
        r.escalas[e.id] = e;
    }
    r.escalas_filtro = j.value("escalas_filtro", std::vector<std::string>{});
    r.familia_menor = j.at("familias").at("menor").get<std::vector<std::string>>();
    r.familia_mayor = j.at("familias").at("mayor").get<std::vector<std::string>>();
    r.caracteres = j.at("caracteres").get<std::vector<std::string>>();
    for (auto it = j.at("estilos").begin(); it != j.at("estilos").end(); ++it)
        r.estilos[it.key()] = leerPerfil(it.key(), it.value());
    for (auto it = j.at("productores").begin(); it != j.at("productores").end(); ++it)
        r.productores[it.key()] = leerPerfil(it.key(), it.value());
    return r;
}

Reglas Reglas::cargarArchivo(const std::string& ruta) {
    std::ifstream f(ruta, std::ios::binary);
    if (!f) throw std::runtime_error("No se puede abrir el archivo de reglas: " + ruta);
    std::stringstream ss;
    ss << f.rdbuf();
    return cargarTexto(ss.str());
}

const Escala& Reglas::escala(const std::string& id) const {
    const auto it = escalas.find(id);
    if (it == escalas.end()) throw std::invalid_argument("Escala desconocida: " + id);
    return it->second;
}

bool Reglas::esFamiliaMenor(const std::string& e) const {
    return std::find(familia_menor.begin(), familia_menor.end(), e) != familia_menor.end();
}

Perfil Reglas::resolver(const std::string& estilo, const std::string& productor) const {
    const bool sinEstilo = estilo.empty() || estilo == "ninguno";
    const bool sinProductor = productor.empty() || productor == "ninguno";
    if (sinEstilo && sinProductor) throw std::invalid_argument("Elige un estilo, un productor o los dos.");

    const Perfil* pe = nullptr;
    const Perfil* pp = nullptr;
    if (!sinEstilo) {
        const auto it = estilos.find(estilo);
        if (it == estilos.end()) throw std::invalid_argument("Estilo desconocido: " + estilo);
        pe = &it->second;
    }
    if (!sinProductor) {
        const auto it = productores.find(productor);
        if (it == productores.end()) throw std::invalid_argument("Productor desconocido: " + productor);
        pp = &it->second;
    }
    if (!pp) return *pe;  // solo estilo
    if (!pe) return *pp;  // solo productor: su perfil completo

    // Estilo + productor: del productor, grados, transiciones, intervalos y ráfagas.
    Perfil p = *pe;
    p.id = pe->id + "+" + pp->id;
    p.nombre = pe->nombre + " + " + pp->nombre;
    p.grados = pp->grados;
    p.colores = pp->colores;
    p.inicio_frase = pp->inicio_frase;
    p.fin_frase = pp->fin_frase;
    p.transiciones = pp->transiciones;
    p.intervalos = pp->intervalos;
    p.rafaga = pp->rafaga;
    p.extensiones = pp->extensiones;  // tipo de acorde del productor (add9, sus2...) [REVISAR]
    for (const auto& r : pp->revisar) p.revisar.push_back("(productor) " + r);
    return p;
}

}  // namespace pmidi
