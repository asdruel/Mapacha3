#pragma once
#include <lib/glad/glad.h>
#include <vector>

class VAO_openGL
{

    public:

        VAO_openGL();

        ~VAO_openGL();

        void enlazar() const;

        void desenlazar() const;

        void configurar(GLuint a, GLuint b, GLsizei stride, GLuint c);

        void liberar();

        VAO_openGL(const VAO_openGL&) = delete;
        VAO_openGL& operator=(const VAO_openGL&) = delete;

        VAO_openGL(VAO_openGL&& otro) noexcept ;

        VAO_openGL& operator=(VAO_openGL&& otro) noexcept;

    private:

        GLuint  id = 0;
};