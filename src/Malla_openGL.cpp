
#include <Malla_openGL.h>
#include <utility>
#include <stdexcept>

Malla_openGL::Malla_openGL(const std::vector<float>& vertices, const std::vector<unsigned int>& indices, Formulario_malla info)
    :VBO(), EBO(), VAO(),
    cantidad_indices(static_cast<GLsizei>(indices.size())), 
    figura(traducir(info.topologia)),
    capacidad_vbo(vertices.size() * sizeof(float)),
    capacidad_ebo(indices.size() * sizeof(unsigned int))
{
    VAO.enlazar();

    VBO.subir(GL_ARRAY_BUFFER, vertices, traducir(info.uso));

    EBO.subir(GL_ELEMENT_ARRAY_BUFFER, indices, traducir(info.uso));

    int total = 0;
    for(int i = 0; i < info.atributos.size() ; i++)
    {
        total += info.atributos[i];
    }

    const GLsizei stride = total * sizeof(float);

    int acumulado = 0;
    for(int i = 0; i < info.atributos.size() ; i++)
    {
        VAO.configurar(i, info.atributos[i], stride, acumulado);
        acumulado += info.atributos[i];
    }

    VAO.desenlazar();
}

Malla_openGL::~Malla_openGL()
{

}

void Malla_openGL::dibujar() const
{
    VAO.enlazar();

    glDrawElements(figura, cantidad_indices, GL_UNSIGNED_INT, nullptr);

    VAO.desenlazar();
}

GLenum Malla_openGL::traducir(Formulario_malla::Topologia topologia)
{
    switch (topologia)
    {
        case Formulario_malla::Topologia::LINEAS: return GL_LINES;
        case Formulario_malla::Topologia::PUNTOS: return GL_POINTS;
        default:                                  return GL_TRIANGLES;
    }
}

GLenum Malla_openGL::traducir(Formulario_malla::Modo modo)
{
    return (modo == Formulario_malla::Modo::DINAMICO) ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW;
}

// Permitido mover: se transfiere la propiedad.
// ---------------------------------------------------------------
Malla_openGL::Malla_openGL(Malla_openGL&& otra) noexcept
    : VBO(std::move(otra.VBO)), EBO(std::move(otra.EBO)), VAO(std::move(otra.VAO)),
    cantidad_indices(otra.cantidad_indices), 
    figura(otra.figura),
     capacidad_vbo(otra.capacidad_vbo), capacidad_ebo(otra.capacidad_ebo)
{
    otra.cantidad_indices = 0;
    otra.capacidad_vbo = 0;
    otra.capacidad_ebo = 0;
    otra.figura = GL_TRIANGLES;
}

Malla_openGL& Malla_openGL::operator=(Malla_openGL&& otra) noexcept
{
    if (this != &otra)
    {
        VBO = std::move(otra.VBO);
        EBO = std::move(otra.EBO);
        VAO = std::move(otra.VAO);

        cantidad_indices = otra.cantidad_indices;
        figura = otra.figura;
        capacidad_vbo = otra.capacidad_vbo;
        capacidad_ebo = otra.capacidad_ebo;

        otra.cantidad_indices = 0;
        otra.capacidad_vbo = 0;
        otra.capacidad_ebo = 0;
        otra.figura = GL_TRIANGLES;
    }
    return *this;
}

void Malla_openGL::actualizar(const std::vector<float>& vertices, const std::vector<unsigned int>& indices)
{
  const GLsizeiptr bytes_v = vertices.size() * sizeof(float);
  const GLsizeiptr bytes_i = indices.size() * sizeof(unsigned int);

  VAO.enlazar();

  VBO.enlazar(GL_ARRAY_BUFFER);
  if (bytes_v > capacidad_vbo)
  {
    capacidad_vbo = bytes_v * 2;   // el doble, para no reservar en cada línea
    VBO.configurar(GL_ARRAY_BUFFER, capacidad_vbo, nullptr, GL_DYNAMIC_DRAW);
  }
  glBufferSubData(GL_ARRAY_BUFFER, 0, bytes_v, vertices.data());

  EBO.enlazar(GL_ELEMENT_ARRAY_BUFFER);
  if (bytes_i > capacidad_ebo)
  {
    capacidad_ebo = bytes_i * 2;
    EBO.configurar(GL_ELEMENT_ARRAY_BUFFER, capacidad_ebo, nullptr, GL_DYNAMIC_DRAW);
  }
  glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, bytes_i, indices.data());

  cantidad_indices = static_cast<GLsizei>(indices.size());
  VAO.desenlazar();
}