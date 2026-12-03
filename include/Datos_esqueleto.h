#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include "Id.h"
#include <cstddef>

class Escena;   // el include real va en Datos_esqueleto.cpp

// Máximo de huesos que el shader acepta por esqueleto.
// DEBE coincidir con el tamaño del arreglo u_huesos en principal.glsl.
inline constexpr std::size_t MAX_HUESOS = 128;

// Datos de un skin glTF. Son compartidos por todas las instancias del modelo.
struct Datos_esqueleto
{
  // Índice del nodo glTF de cada hueso, en el orden de skin.joints.
  // El joint k de un vértice (JOINTS_0) es huesos[k], no un índice de nodo.
  std::vector<std::uint32_t> huesos;

  // Inverse bind matrix de cada hueso (mismo orden que 'huesos'), en row-major
  // como el resto de Mate. Lleva un punto del espacio de la malla al del hueso
  // en la pose original. Si el archivo no las trae, son identidades.
  std::vector<std::array<std::array<float, 4>, 4>> ibm;
};

// Calcula la paleta de huesos de UNA instancia: una matriz por hueso, en espacio mundo.
//   paleta[k] = matriz mundo del hueso k * ibm[k]
//
//  - 'nodos_instancia' traduce índice de nodo glTF -> Modelo de esta instancia
//    (es Modelo_importado::nodos, el mismo que usa el Reproductor).
//  - Hay que llamarla DESPUÉS de escena.actualizar_matrices().
//  - Si un hueso no existe en la instancia, su matriz queda como identidad.
//  - 'paleta' se redimensiona; se puede reutilizar el mismo vector cada frame.
void calcular_paleta(const Escena& escena, const Datos_esqueleto& esqueleto,
                     const std::vector<Modelo>& nodos_instancia,
                     std::vector<std::array<std::array<float, 4>, 4>>& paleta);