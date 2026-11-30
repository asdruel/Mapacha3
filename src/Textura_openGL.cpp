#include <Textura_openGL.h>

// Capa de entrada: traduce y delega
Textura_openGL::Textura_openGL(const Formulario_imagen& imagen, const Formulario_textura& o)
{
  subir(imagen.pixeles.data(), imagen.ancho, imagen.alto,
        o.es_color ? GL_SRGB8_ALPHA8 : GL_RGBA8,
        traducir(o.envoltura_s),
        traducir(o.envoltura_t),
        traducir_reducir(o.filtro_reducir, o.mipmaps),
        traducir_ampliar(o.filtro_ampliar),
        o.mipmaps);
}

Textura_openGL Textura_openGL::blanca()
{
  Formulario_imagen imagen;
  imagen.pixeles = { 255, 255, 255, 255 };
  imagen.ancho = 1;
  imagen.alto  = 1;

  Formulario_textura o;
  o.es_color = false;   // sin sRGB: el blanco da igual
  return Textura_openGL(imagen, o);
}

// Capa de traducción
GLint Textura_openGL::traducir(Formulario_textura::Envoltura e)
{
  switch (e)
  {
    case Formulario_textura::Envoltura::ESPEJO: return GL_MIRRORED_REPEAT;
    case Formulario_textura::Envoltura::BORDE:  return GL_CLAMP_TO_EDGE;
    default:                                  return GL_REPEAT;
  }
}

GLint Textura_openGL::traducir_ampliar(Formulario_textura::Filtro f)
{
  return (f == Formulario_textura::Filtro::LINEAL) ? GL_LINEAR : GL_NEAREST;
}

// Sin mipmaps, un filtro *_MIPMAP_* dejaría la textura incompleta (negra)
GLint Textura_openGL::traducir_reducir(Formulario_textura::Filtro f, bool con_mipmaps)
{
  const bool lineal = (f == Formulario_textura::Filtro::LINEAL);
  if (con_mipmaps) return lineal ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST;
  return lineal ? GL_LINEAR : GL_NEAREST;
}

// Capa OpenGL pura
void Textura_openGL::subir(const unsigned char* rgba, int ancho, int alto,
                           GLint formato_interno, GLint wrap_s, GLint wrap_t,
                           GLint filtro_reducir, GLint filtro_ampliar, bool con_mipmaps)
{
  glGenTextures(1, &m_id);
  glBindTexture(GL_TEXTURE_2D, m_id);

  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, formato_interno, ancho, alto, 0,
               GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  if (con_mipmaps) glGenerateMipmap(GL_TEXTURE_2D);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_s);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_t);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filtro_reducir);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filtro_ampliar);

  glBindTexture(GL_TEXTURE_2D, 0);
}

Textura_openGL::~Textura_openGL() { liberar(); }

Textura_openGL::Textura_openGL(Textura_openGL&& otra) noexcept : m_id(otra.m_id)
{
  otra.m_id = 0;
}

Textura_openGL& Textura_openGL::operator=(Textura_openGL&& otra) noexcept
{
  if (this != &otra)
  {
    liberar();
    m_id = otra.m_id;
    otra.m_id = 0;
  }
  return *this;
}

void Textura_openGL::activar(unsigned int unidad) const
{
  glActiveTexture(GL_TEXTURE0 + unidad);
  glBindTexture(GL_TEXTURE_2D, m_id);
}

void Textura_openGL::liberar()
{
  glDeleteTextures(1, &m_id);   // ignora el 0
  m_id = 0;
}