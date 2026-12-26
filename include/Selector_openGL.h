#pragma once
#include <array>
#include <lib/glad/glad.h>
#include <Escena.h>
#include <Gestor.h>
#include <Shader_openGL.h>

class Selector_openGL
{
  public:
    Selector_openGL();
    ~Selector_openGL();
    Selector_openGL(const Selector_openGL&) = delete;
    Selector_openGL& operator=(const Selector_openGL&) = delete;

    // x, y en píxeles del framebuffer, con y desde arriba
    std::array<std::uint32_t, 4> seleccionar(const Escena &escena, const Gestor &gestor,
                const std::array<std::array<float, 4>, 4> &vp,
                int x, int y, int ancho, int alto, Nodo ignorar);

  private:
    void redimensionar(int ancho, int alto);

    Shader_openGL m_shader{"shaders/seleccion.glsl"};
    GLuint m_fbo = 0, m_color = 0, m_profundidad = 0;
    int m_ancho = 0, m_alto = 0;
};