#pragma once

#include <array>

namespace Mate
{
  //CONTANTES
  
  inline constexpr float PI = 3.14159265358979f;

  inline constexpr std::array<float, 4> color_identidad = {1.0f, 1.0f, 1.0f, 1.0f};

  inline constexpr std::array<std::array<float, 4>, 4> matriz_identidad= 
  {{
      { 1, 0, 0, 0 },
      { 0, 1, 0, 0 },
      { 0, 0, 1, 0 },
      { 0, 0, 0, 1 }
  }};
  
  // Principalmente para Puntos tridimensionales
  struct Trio 
  {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
  };

  // Principalmente para Cuaterniones
  struct Cuate
  {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;   // identidad: no gira
  };

  struct Color
  {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f; 
  };

  std::array<std::array<float, 4>, 4> obtener_m_escala(float s);

  std::array<std::array<float, 4>, 4> obtener_m_escala(float sx, float sy, float sz);
  
  std::array<std::array<float, 4>, 4> obtener_m_rotacionZ(float angulo);
  
  std::array<std::array<float, 4>, 4> obtener_m_rotacionX(float angulo);
  
  std::array<std::array<float, 4>, 4> obtener_m_rotacionY(float angulo);
  
  std::array<std::array<float, 4>, 4> obtener_m_traslacion(float tx, float ty, float tz);
  
  std::array<std::array<float, 4>, 4> obtener_m_proyeccion(float fov, float aspecto, float cerca, float lejos);

  std::array<std::array<float, 4>, 4> obtener_m_ortografica(float izq, float der, float abajo, float arriba, float cerca, float lejos);
  
  std::array<float, 4> x_m_v(const std::array<std::array<float, 4>, 4>& matriz, const std::array<float, 4>& punto);
  
  std::array<std::array<float, 4>, 4> x_m_m( const std::array<std::array<float, 4>, 4>& A, const std::array<std::array<float, 4>, 4>& B);
  
  float x_punto(const std::array<float, 3>& a, const std::array<float, 3>& b);
  
  std::array<float, 3> x_cruz(const std::array<float, 3>& a, const std::array<float, 3>& b);
  
  std::array<float, 3> normalizar(const std::array<float, 3>& v) ;

  Cuate q_desde_eje(const std::array<float, 3>& eje, float angulo);
  Cuate x_q_q(const Cuate& a, const Cuate& b);
  Cuate normalizar_q(const Cuate& q);
  Cuate slerp(const Cuate& a, const Cuate& b, float t);
  std::array<std::array<float, 4>, 4> obtener_m_rotacion(const Cuate& q);

  // Matriz para transformar normales: inversa traspuesta de la parte 3x3 de la matriz de modelo
  std::array<std::array<float, 3>, 3> obtener_m_normal(const std::array<std::array<float, 4>, 4>& modelo);
}