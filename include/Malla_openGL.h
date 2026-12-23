#pragma once

#include <lib/glad/glad.h>
#include <vector>
#include "Buffer_openGL.h"
#include "VAO_openGL.h"
#include <Formulario.h>

class Malla_openGL
{

    public:

        Malla_openGL(const std::vector<float>& vertices, const std::vector<unsigned int>& indices, Formulario_malla info = Formulario_malla{});

        ~Malla_openGL();

        void dibujar() const;

        static GLenum traducir(Formulario_malla::Topologia topologia);

        static GLenum traducir(Formulario_malla::Modo modo);

        // Prohibido copiar: dos objetos no pueden ser dueños del mismo VAO.
        Malla_openGL(const Malla_openGL&) = delete;
        Malla_openGL& operator=(const Malla_openGL&) = delete;

        // Permitido mover: se transfiere la propiedad.
        // ---------------------------------------------------------------
        Malla_openGL(Malla_openGL&& otra) noexcept;

        Malla_openGL& operator=(Malla_openGL&& otra) noexcept;

        void actualizar(const std::vector<float>& vertices, const std::vector<unsigned int>& indices);

        // Cuántos índices caben en el buffer reservado
        std::size_t obt_capacidad_indices() const { return capacidad_ebo / sizeof(unsigned int); }

    private:

        Buffer_openGL VBO;
        Buffer_openGL EBO;
        VAO_openGL VAO;
        GLsizei cantidad_indices;
        GLenum  figura;
        GLsizeiptr capacidad_vbo = 0;   // bytes reservados en el buffer de vértices
        GLsizeiptr capacidad_ebo = 0;   // bytes reservados en el buffer de índices
};