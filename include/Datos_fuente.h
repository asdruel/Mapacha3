#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include "Id.h"

class Gestor;

// Una fuente MSDF: atlas (png) + métricas de glifos (json de msdf-atlas-gen).
// Se carga UNA vez; muchos textos la comparten.
class Datos_fuente
{
  public:
    Datos_fuente(const std::string& ruta_json, const std::string& ruta_png, Gestor& gestor);

    // Crea la malla de un texto. 'tamano' = alto de 1 em en unidades del mundo.
    // Soporta '\n' y UTF-8. Lanza std::runtime_error si no hay nada dibujable.
    Malla crear_malla_texto(const std::string& texto, float tamano, Gestor& gestor) const;

    // Material compartido por todos los textos de esta fuente

    Malla crear_malla_texto_dinamico(int max_caracteres, Gestor& gestor) const;

    void actualizar_malla_texto(Malla malla, const std::string& texto, float tamano, Gestor& gestor) const;

    Textura obt_atlas() const { return m_atlas; }
    float   obt_rango_px() const { return m_rango_px; }



  private:
    struct Glifo
    {
      float avance = 0.0f;          // en em
      bool  dibujable = false;      // el espacio no tiene forma
      float x0 = 0, y0 = 0, x1 = 0, y1 = 0;   // rectángulo en el plano (em), respecto al cursor
      float u0 = 0, v0 = 0, u1 = 0, v1 = 0;   // UV; (u0,v0) = esquina inferior-izquierda
    };

    const Glifo* buscar(std::uint32_t codigo) const;
    float kerning(std::uint32_t a, std::uint32_t b) const;

    void generar_geometria(const std::string& texto, float tamano,
                       std::vector<float>& vertices, std::vector<unsigned int>& indices) const;

    std::unordered_map<std::uint32_t, Glifo> m_glifos;
    std::unordered_map<std::uint64_t, float> m_kerning;   // (a << 32 | b) -> ajuste en em
    float    m_altura_linea = 1.0f;
    Textura  m_atlas;
    float   m_rango_px = 0.0f;
};