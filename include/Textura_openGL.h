#pragma once

#include <lib/glad/glad.h>
#include "Formulario.h"

class Textura_openGL
{
public:
    // Único constructor: recibe lo mínimo
    explicit Textura_openGL(const Formulario_imagen& imagen, const Formulario_textura& opciones = {});

    ~Textura_openGL();

    Textura_openGL(const Textura_openGL&) = delete;
    Textura_openGL& operator=(const Textura_openGL&) = delete;

    Textura_openGL(Textura_openGL&& otra) noexcept;
    Textura_openGL& operator=(Textura_openGL&& otra) noexcept;

    // Textura blanca de 1x1: valor por defecto cuando no hay textura
    static Textura_openGL blanca();

    void activar(unsigned int unidad = 0) const;

private:
    // Capa de traducción: tu idioma -> constantes GL (no usan el objeto)
    static GLint traducir(Formulario_textura::Envoltura envoltura);
    static GLint traducir_ampliar(Formulario_textura::Filtro filtro);
    static GLint traducir_reducir(Formulario_textura::Filtro filtro, bool con_mipmaps);

    // Capa OpenGL pura: todo llega ya en constantes GL, no decide nada
    void subir(const unsigned char* rgba, int ancho, int alto,
               GLint formato_interno, GLint wrap_s, GLint wrap_t,
               GLint filtro_reducir, GLint filtro_ampliar, bool con_mipmaps);

    void liberar();

    GLuint m_id = 0;
};