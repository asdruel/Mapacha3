#pragma once

#include <vector>

// Cómo se crea y se dibuja una malla. Es tu lenguaje; no conoce OpenGL.
struct Formulario_malla
{
  enum class Topologia { TRIANGULOS, LINEAS, PUNTOS };

  enum class Modo { ESTATICO, DINAMICO };

  Modo uso       = Modo::ESTATICO;
  Topologia topologia = Topologia::TRIANGULOS;

  // Cuántos floats tiene cada atributo del vértice (ubicaciones 0, 1, 2...)
  std::vector<int> atributos = { 3, 3, 2 };   // posición, normal, uv
};

// Cómo se muestrea una textura. Es tu lenguaje; no conoce OpenGL.
struct Formulario_textura
{
  enum class Envoltura { REPETIR, ESPEJO, BORDE };
  enum class Filtro    { CERCANO, LINEAL };

  bool      es_color       = true;    // true = sRGB, false = datos lineales
  Envoltura envoltura_s    = Envoltura::REPETIR;
  Envoltura envoltura_t    = Envoltura::REPETIR;
  Filtro    filtro_ampliar = Filtro::LINEAL;
  Filtro    filtro_reducir = Filtro::LINEAL;
  bool      mipmaps        = true;

  // Preset para el atlas de la fuente
  static Formulario_textura atlas();
};

// Píxeles ya decodificados, listos para subir
struct Formulario_imagen
{
  std::vector<unsigned char> pixeles;   // RGBA, 4 bytes por píxel
  int ancho = 0;
  int alto  = 0;

  // bytes de un PNG/JPG -> píxeles. Lanza std::runtime_error si falla.
  static Formulario_imagen decodificar(const std::vector<unsigned char>& bytes);
};