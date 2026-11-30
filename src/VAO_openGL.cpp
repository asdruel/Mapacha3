
#include <VAO_openGL.h>

VAO_openGL::VAO_openGL()
{
    glGenVertexArrays(1, &id);
}

VAO_openGL::~VAO_openGL()
{
    liberar();
}

void VAO_openGL::enlazar() const
{
    glBindVertexArray(id);
}

void VAO_openGL::desenlazar() const
{
    glBindVertexArray(0);
}

void VAO_openGL::configurar(GLuint a, GLuint b, GLsizei stride, GLuint c)
{
    glEnableVertexAttribArray(a);
    glVertexAttribPointer(a, b, GL_FLOAT, GL_FALSE, stride, (void*)(c * sizeof(float)));
}

void VAO_openGL::liberar()
{
    glDeleteVertexArrays(1, &id);
    id = 0;
}

VAO_openGL::VAO_openGL(VAO_openGL&& otro) noexcept 
    : id(otro.id) 
{ 
    otro.id = 0; 
}

VAO_openGL& VAO_openGL::operator=(VAO_openGL&& otro) noexcept
{
    if (this != &otro)
    {
        liberar();
        id = otro.id;
        otro.id = 0;
    }
    return *this;
}
