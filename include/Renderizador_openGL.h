#pragma once

#include <array>
#include <vector>
#include <Escena.h>

class Gestor;
class Shader_openGL;
class Datos_material;

class Renderizador_openGL
{
  public:
    Renderizador_openGL();

    void dibujar(const Escena& escena, const Gestor& gestor,
                 const Shader_openGL& shader, const Shader_openGL& shader_texto,
                 const std::array<std::array<float, 4>, 4>& vp,
                 float ancho, float alto);

  private:
    // k = número de entrada dentro de la tabla
    void dibujar_modelo(const Escena& escena, const Gestor& gestor, const Shader_openGL& shader,
                        const std::array<std::array<float, 4>, 4>& vp,
                        const Tabla_dibujo& tabla, std::uint32_t k) const;

    void dibujar_textos(const Escena& escena, const Gestor& gestor, const Shader_openGL& shader_texto,
                        const Tabla_dibujo& tabla,
                        const std::array<std::array<float, 4>, 4>& matriz) const;

    void aplicar_material(const Datos_material& material, const Mate::Color& tinte,
                          const Shader_openGL& shader, const Gestor& gestor) const;

    std::vector<std::uint32_t> m_transparentes;   // entradas de la tabla 'mallas'
};