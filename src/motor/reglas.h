// Reglas de generación: se leen de reglas/pmidi_reglas.json.
#pragma once

#include <array>
#include <map>
#include <string>
#include <vector>

namespace pmidi {

struct Escala {
    std::string id;
    std::string nombre;
    std::vector<int> notas;          // semitonos desde la tónica
    std::vector<std::string> pasos;  // función de cada nota: "1", "2", "3", "b5"...
};

struct Progresion {
    std::vector<std::string> acordes;  // un elemento por compás; "I7 IV7" = dos acordes en el compás
    double peso = 1;
    std::vector<std::string> escalas;  // escalas compatibles (vacío = según la familia del primer acorde)
};

struct Forma {
    std::vector<std::string> bloques;  // "A", "A'", "B"...
    double peso = 1;
};

struct Rafaga {
    double prob = 0;
    std::map<int, double> largo;  // número de notas -> peso
    double ioi1 = 0.5;            // proporción a semicorchea (el resto, a corchea)
};

// Capa de acordes que acompaña a la melodía.
struct CapaAcordes {
    std::map<std::string, double> ritmos;  // sostenido, pulso, charleston, empujado, gospel, shuffle, golpes
    std::map<std::string, double> voicings;  // cerrado, sin_fundamental, quinta
    int notas_min = 3, notas_max = 4;
    int reg_lo = 48, reg_hi = 67;  // MIDI
    int vel_min = 55, vel_max = 80;
};

// Notas que complementan a los acordes por encima (arpegios y adornos dentro de la escala).
struct Complemento {
    std::vector<std::pair<std::vector<int>, double>> figuras;  // ritmo en ticks desde el inicio de la figura -> peso
    std::map<int, double> inicio;  // semicorchea del compás donde empieza la figura -> peso
    double paso_escala = 0.2;      // probabilidad de nota de paso de la escala entre dos notas del acorde
    int rango = 14;                // semitonos por encima del acorde
    int vel_min = 60, vel_max = 90;
    double legato = 0.85;
    double densidad = 0.6;         // proporción de compases con figura (en el carácter «Con adornos»)
};

struct Perfil {
    std::string id, nombre, tipo, fuente;

    double tempo_min = 60, tempo_max = 180;
    bool medio_tiempo = false;

    std::map<std::string, double> escalas;

    std::map<std::string, double> grados;  // por paso
    std::map<std::string, double> colores;  // notas fuera de escala (grado cromático -> peso)
    std::map<std::string, double> inicio_frase, fin_frase;
    std::map<std::string, std::map<std::string, double>> transiciones;
    std::map<int, double> intervalos;  // semitonos con signo (-13 / 13 = más de una octava)

    std::string modo_ritmo = "libre";
    std::array<double, 16> pos16{};
    std::map<int, double> ioi;  // semicorcheas -> peso
    int npc_min = 3, npc_def = 4, npc_max = 6;  // notas de esqueleto por compás
    double legato = 0.9;
    double tresillos_pct = 0;
    double compas_par = 1;  // densidad de los compases pares (2, 4, 6, 8)

    std::map<int, double> bucle;  // largo del bucle melódico en compases -> peso
    std::vector<Progresion> progresiones;
    std::map<int, std::vector<Forma>> formas;

    Rafaga rafaga;
    double melisma = 0, apoyatura = 0;

    double notas_acorde_pct = 65;
    int registro_centro = 69, registro_rango = 17;

    double hum_ms = 10, hum_vel = 8, retraso_ms = 0;
    double swing_pct = 50;
    int swing_rejilla = 16;
    int vel_min = 70, vel_max = 110, vel_acento = 10;

    std::map<std::string, double> extensiones;  // tipo de acorde: triada, quinta, add9, sus2, septima, novena, oncena
    CapaAcordes acordes;
    Complemento complemento;
    std::map<std::string, double> arpegios;  // cómo se arpegia el acorde: arp8, arp16, tresillo, rodado
    std::vector<std::string> revisar;
};

class Reglas {
public:
    static Reglas cargarArchivo(const std::string& ruta);
    static Reglas cargarTexto(const std::string& texto);

    // Perfil final según los filtros. "ninguno" en estilo o productor.
    // Lanza std::invalid_argument si no existe o si los dos son "ninguno".
    Perfil resolver(const std::string& estilo, const std::string& productor) const;

    const Escala& escala(const std::string& id) const;
    bool esFamiliaMenor(const std::string& escala) const;

    std::map<std::string, Escala> escalas;
    std::vector<std::string> escalas_filtro;
    std::vector<std::string> familia_menor, familia_mayor;
    std::vector<std::string> caracteres;
    std::map<std::string, Perfil> estilos, productores;
};

}  // namespace pmidi
