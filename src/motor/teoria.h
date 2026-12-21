// Teoría: grados, tipos de acorde y escala menor natural.
#pragma once

#include <string>
#include <vector>

namespace pmidi {

// Semitonos del grado sobre la tónica (I = 0, bIII = 3...). -1 si no existe.
int semitonosGrado(const std::string& grado);
// Grado que está a esos semitonos de la tónica (0..11).
const std::string& gradoDeSemitonos(int s);

// Intervalos del tipo de acorde desde la fundamental (puede pasar de 12). nullptr si no existe.
const std::vector<int>* intervalosTipo(const std::string& tipo);
// Quinta, tríadas y sus: pesan menos para que salgan acordes con más color.
bool tipoSimple(const std::string& tipo);

// Escala menor natural (selector de escala y modo: pendiente para futuras versiones).
const std::vector<int>& escalaMenor();
// Todas las notas del acorde dentro de la escala (no depende de la tónica).
bool enEscala(const std::string& grado, const std::string& tipo);

// Im9, bVImaj7#11, V5...
std::string simbolo(const std::string& grado, const std::string& tipo);
// Do, Do#, Re...
std::string nombreNota(int clase);
// "C", "C#", "Db"... -> 0..11; -1 si no se entiende.
int notaDesdeTexto(const std::string& s);

}  // namespace pmidi
