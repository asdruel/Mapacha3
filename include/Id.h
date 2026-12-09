#pragma once

#include <cstdint>

inline constexpr std::uint32_t ID_INVALIDO = 0xFFFFFFFF;

// Identificadores de recursos. Cada uno tiene su propio tipo para no mezclarlos por error.

struct Textura
{
  std::uint32_t valor = 0;   // 0 = textura blanca por defecto
};

struct Material
{
  std::uint32_t valor = 0;
};

struct Malla
{
  std::uint32_t valor = ID_INVALIDO;   // inválido hasta que el Gestor asigne uno
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Nodo
{
  std::uint32_t valor = ID_INVALIDO;
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Modelo
{
  std::uint32_t valor = ID_INVALIDO;
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Texto
{
  std::uint32_t valor = ID_INVALIDO;
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Texto_hud
{
  std::uint32_t valor = ID_INVALIDO;
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Forma_hud
{
  std::uint32_t valor = ID_INVALIDO;
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Piel
{
  std::uint32_t valor = ID_INVALIDO;
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Fuente
{
  std::uint32_t valor = ID_INVALIDO;
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Animacion
{
  std::uint32_t valor = ID_INVALIDO;   // inválido hasta que el Gestor asigne uno
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Esqueleto
{
  std::uint32_t valor = ID_INVALIDO;   // inválido hasta que el Gestor asigne uno
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Sonido
{
  std::uint32_t valor = ID_INVALIDO;   // inválido hasta que Motor_audio asigne uno
  bool valido() const { return valor != ID_INVALIDO; }
};

struct Voz
{
  std::uint32_t valor = ID_INVALIDO;   // inválido hasta que Motor_audio asigne uno
  bool valido() const { return valor != ID_INVALIDO; }
};