
#include <Buffer_openGL.h>

Buffer_openGL::Buffer_openGL()
{
    glGenBuffers(1, &id);
}

Buffer_openGL::~Buffer_openGL()
{
    liberar();
}

void Buffer_openGL::liberar()
{
    glDeleteBuffers(1, &id);
    id = 0;
}

// Permitido mover: se transfiere la propiedad.
Buffer_openGL::Buffer_openGL(Buffer_openGL&& otro) noexcept
    : id(otro.id)
{
    otro.id = 0;
}

Buffer_openGL& Buffer_openGL::operator=(Buffer_openGL&& otro) noexcept
{
    if (this != &otro)
    {
        liberar();

        id = otro.id;
        otro.id = 0;
    }
    return *this;
}

void Buffer_openGL::enlazar(GLenum objetivo)
{
    glBindBuffer(objetivo, id);
}

void Buffer_openGL::desenlazar(GLenum objetivo)
{
    glBindBuffer(objetivo, 0);
}

void Buffer_openGL::configurar(GLenum objetivo, GLsizeiptr bytes, const void* datos, GLenum modo)
{
    glBufferData(objetivo, bytes, datos, modo);
}

template <typename T>
void Buffer_openGL::subir(GLenum objetivo, const std::vector<T>& vector, GLenum modo)
{
    enlazar(objetivo);
    configurar(objetivo, vector.size() * sizeof(T), vector.data(), modo);
}

// Instanciaciones explícitas para los tipos que vas a usar:
template void Buffer_openGL::subir<float>(unsigned int, const std::vector<float>&, unsigned int);
template void Buffer_openGL::subir<unsigned int>(unsigned int, const std::vector<unsigned int>&, unsigned int);
