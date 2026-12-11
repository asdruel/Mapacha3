#include <Shader_openGL.h>
#include <Archivo.h>

#include <lib/glad/glad.h>

#include <sstream>
#include <stdexcept>
#include <utility>
#include <iostream>

// ---------------------------------------------------------------
// Auxiliares locales a este .cpp
// ---------------------------------------------------------------
namespace
{
  // Parte el texto en la sección vertex y la sección fragment
  void separar_fuente(const std::string& fuente, std::string& vertex, std::string& fragment)
  {
    enum class Seccion { NINGUNA, VERTEX, FRAGMENT };
    Seccion actual = Seccion::NINGUNA;

    std::istringstream flujo(fuente);
    std::string linea;

    while (std::getline(flujo, linea))
    {
      // Archivos con finales de línea de Windows: quita el '\r' sobrante
      if (!linea.empty() && linea.back() == '\r')
        linea.pop_back();

      if (linea.find("#shader") != std::string::npos)
      {
        if      (linea.find("vertex")   != std::string::npos) actual = Seccion::VERTEX;
        else if (linea.find("fragment") != std::string::npos) actual = Seccion::FRAGMENT;
        continue;
      }

      if      (actual == Seccion::VERTEX)   vertex   += linea + '\n';
      else if (actual == Seccion::FRAGMENT) fragment += linea + '\n';
    }
  }

  // Compila una etapa. Si falla, libera lo que creó y lanza excepción.
  unsigned int compilar(GLenum tipo, const std::string& codigo, const char* nombre_tipo, const std::string& ruta)
  {
    const unsigned int id = glCreateShader(tipo);
    const char* fuente = codigo.c_str();
    glShaderSource(id, 1, &fuente, nullptr);
    glCompileShader(id);

    int exito = 0;
    glGetShaderiv(id, GL_COMPILE_STATUS, &exito);
    if (!exito)
    {
      char registro[1024];
      glGetShaderInfoLog(id, sizeof(registro), nullptr, registro);
      glDeleteShader(id);
      throw std::runtime_error(std::string("Error compilando shader ") + nombre_tipo +
                               " de " + ruta + ":\n" + registro);
    }
    return id;
  }
}

// ---------------------------------------------------------------
// Constructor / destructor
// ---------------------------------------------------------------
Shader_openGL::Shader_openGL(const std::string& ruta_archivo)
{
  // Archivo::leer_texto ya lanza excepción si no puede leer
  const std::string fuente = Archivo::leer_texto(ruta_archivo);

  std::string codigo_vertex;
  std::string codigo_fragment;
  separar_fuente(fuente, codigo_vertex, codigo_fragment);

  if (codigo_vertex.empty() || codigo_fragment.empty())
    throw std::runtime_error("Faltan '#shader vertex' o '#shader fragment' en: " + ruta_archivo);

  const unsigned int vertex = compilar(GL_VERTEX_SHADER, codigo_vertex, "VERTEX", ruta_archivo);

  unsigned int fragment = 0;
  try
  {
    fragment = compilar(GL_FRAGMENT_SHADER, codigo_fragment, "FRAGMENT", ruta_archivo);
  }
  catch (...)
  {
    glDeleteShader(vertex);   // no dejar el vertex huérfano
    throw;
  }

  const unsigned int programa = glCreateProgram();
  glAttachShader(programa, vertex);
  glAttachShader(programa, fragment);
  glLinkProgram(programa);

  // Ya enlazado (o fallido) no necesitamos las etapas sueltas
  glDeleteShader(vertex);
  glDeleteShader(fragment);

  int exito = 0;
  glGetProgramiv(programa, GL_LINK_STATUS, &exito);
  if (!exito)
  {
    char registro[1024];
    glGetProgramInfoLog(programa, sizeof(registro), nullptr, registro);
    glDeleteProgram(programa);
    throw std::runtime_error("Error enlazando el programa de " + ruta_archivo + ":\n" + registro);
  }

  ruta = ruta_archivo;
  ID = programa;   // solo se asigna si todo salió bien
}

Shader_openGL::~Shader_openGL() { liberar(); }

// ---------------------------------------------------------------
// Movimiento
// ---------------------------------------------------------------
Shader_openGL::Shader_openGL(Shader_openGL&& otro) noexcept
    : ID(otro.ID),
    ruta(std::move(otro.ruta)),
    m_ubicaciones(std::move(otro.m_ubicaciones))
{
  otro.ID = 0;
}

Shader_openGL& Shader_openGL::operator=(Shader_openGL&& otro) noexcept
{
  if (this != &otro)
  {
    liberar();

    ID = otro.ID;
    ruta = std::move(otro.ruta);
    m_ubicaciones = std::move(otro.m_ubicaciones);

    otro.ID = 0;
    otro.m_ubicaciones.clear();
  }
  return *this;
}

void Shader_openGL::liberar()
{
  if (ID != 0)
    glDeleteProgram(ID);
  ID = 0;
  m_ubicaciones.clear();
}

// ---------------------------------------------------------------
// Uso y uniforms
// ---------------------------------------------------------------
void Shader_openGL::activar() const
{
  glUseProgram(ID);
}

int Shader_openGL::ubicacion(const std::string& nombre) const
{
  auto it = m_ubicaciones.find(nombre);
  if (it != m_ubicaciones.end())
    return it->second;

  const int loc = glGetUniformLocation(ID, nombre.c_str());
  m_ubicaciones[nombre] = loc;

  if (loc == -1)
    std::cerr << "AVISO::SHADER: uniform '" << nombre
              << "' no existe o fue eliminado por no usarse en: " << ruta << "\n";

  return loc;
}

void Shader_openGL::enviar_m4(const std::string& nombre, const std::array<std::array<float, 4>, 4>& matriz) const
{
  // GL_TRUE: transpone, porque tus matrices son row-major
  glUniformMatrix4fv(ubicacion(nombre), 1, GL_TRUE, &matriz[0][0]);
}

void Shader_openGL::enviar_m3(const std::string& nombre, const std::array<std::array<float, 3>, 3>& matriz) const
{
  // GL_TRUE: transpone, porque tus matrices son row-major
  glUniformMatrix3fv(ubicacion(nombre), 1, GL_TRUE, &matriz[0][0]);
}

void Shader_openGL::enviar_m4_arreglo(const std::string& nombre,
                                      const std::array<std::array<float, 4>, 4>* matrices,
                                      std::size_t cantidad) const
{
  // GL_TRUE: transpone, porque tus matrices son row-major
  glUniformMatrix4fv(ubicacion(nombre), static_cast<GLsizei>(cantidad), GL_TRUE, &matrices[0][0][0]);
}

void Shader_openGL::enviar_v4(const std::string& nombre, const std::array<float, 4>& valor) const
{
  glUniform4fv(ubicacion(nombre), 1, valor.data());
}

void Shader_openGL::enviar_v3(const std::string& nombre, const std::array<float, 3>& valor) const
{
  glUniform3fv(ubicacion(nombre), 1, valor.data());
}

void Shader_openGL::enviar_float(const std::string& nombre, float valor) const
{
  glUniform1f(ubicacion(nombre), valor);
}

void Shader_openGL::enviar_int(const std::string& nombre, int valor) const
{
  glUniform1i(ubicacion(nombre), valor);
}

void Shader_openGL::enviar_m3_arreglo(const std::string& nombre,
                                      const std::array<std::array<float, 3>, 3>* matrices,
                                      std::size_t cantidad) const
{
  glUniformMatrix3fv(ubicacion(nombre), static_cast<GLsizei>(cantidad), GL_TRUE, &matrices[0][0][0]);
}