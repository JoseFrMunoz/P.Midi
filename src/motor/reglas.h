// Reglas de generación: se leen de reglas/pmidi_reglas.json (versión 2, herramientas/compilar_reglas.py).
#pragma once

#include <array>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace pmidi {

using Pesos = std::map<std::string, double>;

// Perfil de un estilo, medido en los proyectos de P.P. (modo menor).
struct Estilo {
    std::string id, nombre;
    int proyectos = 0;
    double bpm_p25 = 120, bpm_mediana = 140, bpm_p75 = 160;

    Pesos inicio;                                 // grado con el que empieza el patrón
    std::map<std::string, Pesos> transiciones;    // grado -> grado siguiente
    std::map<std::string, Pesos> tipo_por_grado;  // grado -> tipo de acorde
    std::set<std::string> excluir;                // tipos que el estilo no usa

    Pesos formas;               // forma del patrón de 4 (AAAA, AABB, ABAB...)
    Pesos variaciones;          // compases 5–8 frente a 1–4 (====, xxxx, ===x...)
    Pesos cambios_otro_grado;   // "I → V": salto cuando los compases 5–8 van sobre otro grado
    Pesos cambios_compas_8;     // "I → V": cambio del acorde del compás 8
    double pct_dos_acordes = 25;  // % de compases con dos acordes

    std::array<double, 16> pos16{};          // peso de ataque por semicorchea del compás
    std::map<double, double> duracion_negras;  // duración de golpe (negras) -> peso
    double golpes_mediana = 1;

    std::map<int, double> notas_voicing;  // notas distintas del voicing -> peso
    double abertura = 17, grave = 50, doblaje = 0.5;
};

// Ajustes de la maqueta v6 («más variedad»). No medidos: [REVISAR].
struct Ajustes {
    std::map<int, double> peso_acordes_distintos;  // por número de acordes distintos en el patrón de 4
    Pesos peso_variacion;
    double factor_dos_acordes = 1.9, max_pct_dos_acordes = 60, partir_factor = 0.8;
    double peso_simples = 0.5, prob_inversion_A2 = 0.4;
    int max_tiempos_acorde = 8, grave_minimo = 50;

    // Puntuación de la búsqueda (parte 4). [REVISAR]
    Pesos peso_puntuacion = {{"armonia", 0.30}, {"riqueza", 0.25}, {"ritmo", 0.15},
                             {"voces", 0.15},   {"estructura", 0.10}, {"equilibrio", 0.05}};
    std::map<int, double> punto_acordes_distintos = {{1, 0.15}, {2, 0.8}, {3, 1.0}, {4, 0.95}};
    // Al elegir: puntos que se restan por cada opción ya elegida con la misma forma, variación de 5–8,
    // acorde de entrada o número de acordes distintos. Así la lista no sale cortada por el mismo patrón.
    Pesos diversidad = {{"forma", 3.0}, {"variacion", 2.5}, {"inicio", 1.5}, {"distintos", 1.0}};
    double color_extra = 10;            // % de color por encima de lo medido en P.P. («más riqueza»)
    double golpes_min = 1.5, golpes_max = 3.0;  // golpes por compás sin penalización
    double parecido_max = 0.7;          // parecido máximo entre dos opciones de la misma lista
};

class Reglas {
public:
    static Reglas cargarArchivo(const std::string& ruta);
    static Reglas cargarTexto(const std::string& texto);

    const Estilo& estilo(const std::string& id) const;  // lanza std::invalid_argument si no existe
    // ¿La secuencia "grado:tipo" (sin repetidos seguidos) empieza igual que una progresión de P.P.?
    bool copiaDePP(const std::vector<std::string>& secuencia) const;

    std::map<std::string, Estilo> estilos;
    Ajustes ajustes;

private:
    std::set<std::string> prefijos_pp_;  // prefijos de 1 a 8 acordes de cada progresión de P.P.
};

}  // namespace pmidi
