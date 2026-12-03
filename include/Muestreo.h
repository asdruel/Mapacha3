#pragma once

#include <cstddef>
#include <vector>
#include <Matematica.h>
#include "Clip_animacion.h"

// Funciones puras: reciben un canal y un tiempo y devuelven el valor.
// No conocen la escena ni OpenGL, así que se pueden probar sin GPU.
namespace Muestreo
{
  // Devuelve k tal que tiempos[k] <= t < tiempos[k+1].
  // Si t está antes del primer tiempo devuelve 0; si está en o después del último,
  // devuelve el penúltimo índice (N-2), de modo que k+1 siempre es válido.
  // Requiere al menos 2 tiempos.
  std::size_t buscar_intervalo(const std::vector<float>& tiempos, float t);

  // Valor de un canal de traslación o escala en el tiempo t.
  // Fuera del rango de tiempos, se queda en el primer o último valor.
  Mate::Trio muestrear_trio(const Canal_animacion& canal, float t);

  // Valor de un canal de rotación en el tiempo t (usa slerp en modo lineal).
  Mate::Cuate muestrear_cuate(const Canal_animacion& canal, float t);
}