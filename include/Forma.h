#pragma once
#include <vector>
#include <Gestor.h>

namespace Forma
{
  // Tecnica de renderizado: SMOOTH SHADED
  void crear_cubo_smooth(float s, std::vector<float>& vertices, std::vector<unsigned int>& indices);

  // Tecnica de renderizado: FLAT SHADED
  void crear_cubo_flat(float s, std::vector<float>& vertices, std::vector<unsigned int>& indices);
  
  // Tecnica de renderizado: SMOOTH SHADED
  Malla crear_elipse_smooth(float rx, float ry, float rz, int sectores, int anillos, Gestor& gestor);

  // Tecnica de renderizado: FLAT SHADED
  Malla crear_elipse_flat(float rx, float ry, float rz, int sectores, int anillos, Gestor& gestor);
}