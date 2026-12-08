#pragma once
#include <Gestor.h>

// Todas las formas devuelven una Malla con vértices [px py pz  nx ny nz  u v].
// Las formas 2D (rectángulo y elipse) están en el plano XY, centradas en el origen, con la normal hacia +Z.
// Las medidas son tamaños totales (ancho, alto, profundidad), salvo los radios de las elipses.
namespace Forma
{
  // 2D: ancho en X, alto en Y. UV de 0 a 1.
  Malla crear_rectangulo(float ancho, float alto, Gestor& gestor);

  // 2D: rx y ry son radios. 'sectores' = lados del polígono (mínimo 3). La textura queda inscrita en su caja.
  Malla crear_elipse(float rx, float ry, int sectores, Gestor& gestor);

  // 3D, FLAT: 24 vértices (4 por cara), cada cara con su UV completo.
  Malla crear_ortoedro(float ancho, float alto, float profundidad, Gestor& gestor);

  // 3D, SMOOTH SHADED
  Malla crear_elipsoide_smooth(float rx, float ry, float rz, int sectores, int anillos, Gestor& gestor);

  // 3D, FLAT SHADED
  Malla crear_elipsoide_flat(float rx, float ry, float rz, int sectores, int anillos, Gestor& gestor);

  Malla crear_cuadrado(float lado, Gestor& gestor);

  Malla crear_circulo(float radio, int sectores, Gestor& gestor);

  Malla crear_cubo(float lado, Gestor& gestor);

  Malla crear_esfera_smooth(float radio, int sectores, int anillos, Gestor& gestor);

  Malla crear_esfera_flat(float radio, int sectores, int anillos, Gestor& gestor);
}