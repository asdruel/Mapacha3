#pragma once
#include <lib/glad/glad.h>
#include <vector>

class Buffer_openGL
{

    public:

        Buffer_openGL();

        ~Buffer_openGL();

        void liberar();

        // Prohibido copiar: dos objetos no pueden ser dueños del mismo buffer.
        Buffer_openGL(const Buffer_openGL&) = delete;
        Buffer_openGL& operator=(const Buffer_openGL&) = delete;

        // Permitido mover: se transfiere la propiedad.
        Buffer_openGL(Buffer_openGL&& otro) noexcept;
        Buffer_openGL& operator=(Buffer_openGL&& otro) noexcept;

        void enlazar(GLenum objetivo);

        void desenlazar(GLenum objetivo);

        void configurar(GLenum objetivo, GLsizeiptr bytes, const void* datos, GLenum modo);

        template <typename T>
        void subir(GLenum objetivo, const std::vector<T>& vector, GLenum modo);


    private:

        GLuint  id = 0;
};