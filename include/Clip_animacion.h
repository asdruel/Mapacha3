#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Qué propiedad del nodo modifica un canal
enum class Propiedad_canal { TRASLACION, ROTACION, ESCALA };

// Cómo se calcula el valor entre dos keyframes
enum class Interpolacion { LINEAL, ESCALON, SPLINE_CUBICA };

// Un canal: "esta propiedad de este nodo cambia así a lo largo del tiempo".
struct Canal_animacion
{
  // Índice del nodo glTF al que apunta. El Reproductor lo traduce al Modelo
  // concreto de cada instancia.
  std::uint32_t   nodo_local = 0;
  Propiedad_canal propiedad  = Propiedad_canal::TRASLACION;
  Interpolacion   modo       = Interpolacion::LINEAL;

  // N tiempos en segundos, ascendentes.
  std::vector<float> tiempos;

  // Valores, N elementos de 3 floats (traslación, escala) o 4 (rotación x,y,z,w).
  // Con SPLINE_CUBICA hay 3 elementos por keyframe, en este orden:
  // tangente de entrada, valor, tangente de salida.
  std::vector<float> valores;
};

// Una animación completa: varios canales que avanzan juntos.
struct Clip_animacion
{
  std::string nombre;
  float duracion = 0.0f;   // el mayor de los tiempos de todos los canales
  std::vector<Canal_animacion> canales;
};