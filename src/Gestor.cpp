#include <Gestor.h>

#include <stdexcept>
#include <utility>
#include <Archivo.h>

Gestor::Gestor()
{
  m_texturas.push_back(Textura_openGL::blanca());   // id 0
  m_materiales.emplace_back();
}

// ---------------------------------------------------------------
// Texturas
// ---------------------------------------------------------------
Textura Gestor::crear_textura(const std::string& ruta, const Formulario_textura& opciones)
{
  try
  {
    return crear_textura(Archivo::leer_binario(ruta), opciones);
  }
  catch (const std::exception& e)
  {
    throw std::runtime_error("Textura '" + ruta + "': " + e.what());
  }
}

Textura Gestor::crear_textura(const std::vector<unsigned char>& bytes_imagen, const Formulario_textura& opciones)
{
  m_texturas.emplace_back(Formulario_imagen::decodificar(bytes_imagen), opciones);
  return Textura{ static_cast<std::uint32_t>(m_texturas.size() - 1) };
}

const Textura_openGL& Gestor::obt_textura(Textura id) const
{
  if (id.valor >= m_texturas.size())
  {
    return m_texturas[0];   // blanca por defecto
  }
  return m_texturas[id.valor];
}

// ---------------------------------------------------------------
// Mallas
// ---------------------------------------------------------------
Malla Gestor::crear_malla(const std::vector<float>& vertices, const std::vector<unsigned int>& indices,
                          const Formulario_malla& formulario)
{
  m_mallas.emplace_back(vertices, indices, formulario);
  m_geometrias.push_back({ vertices, indices, formulario });
  return Malla{ static_cast<std::uint32_t>(m_mallas.size() - 1) };
}

void Gestor::actualizar_malla(Malla id, const std::vector<float>& v, const std::vector<unsigned int>& i)
{
  if (!id.valido() || id.valor >= m_mallas.size())
    throw std::runtime_error("Gestor: Id_malla invalido");
  m_mallas[id.valor].actualizar(v, i);
  
  m_geometrias[id.valor].vertices = v;
  m_geometrias[id.valor].indices = i;
}

// Gestor.cpp
Material Gestor::crear_material(Datos_material material)
{
  m_materiales.push_back(std::move(material));
  return Material{ static_cast<std::uint32_t>(m_materiales.size() - 1) };
}

const Datos_material& Gestor::obt_material(Material id) const
{
  if (id.valor >= m_materiales.size())
    throw std::runtime_error("Gestor: Id_material invalido");
  return m_materiales[id.valor];
}


const Malla_openGL& Gestor::obt_malla(Malla id) const
{
  if (!id.valido() || id.valor >= m_mallas.size())
  {
    throw std::runtime_error("Gestor: Id_malla invalido");
  }
  return m_mallas[id.valor];
}

// ---------------------------------------------------------------
// Animaciones
// ---------------------------------------------------------------
Animacion Gestor::crear_animacion(Clip_animacion clip)
{
  m_animaciones.push_back(std::move(clip));
  return Animacion{ static_cast<std::uint32_t>(m_animaciones.size() - 1) };
}

const Clip_animacion& Gestor::obt_animacion(Animacion id) const
{
  if (!id.valido() || id.valor >= m_animaciones.size())
  {
    throw std::runtime_error("Gestor: Id_animacion invalido");
  }
  return m_animaciones[id.valor];
}

// ---------------------------------------------------------------
// Esqueletos
// ---------------------------------------------------------------
Esqueleto Gestor::crear_esqueleto(Datos_esqueleto esqueleto)
{
  m_esqueletos.push_back(std::move(esqueleto));
  return Esqueleto{ static_cast<std::uint32_t>(m_esqueletos.size() - 1) };
}

const Datos_esqueleto& Gestor::obt_esqueleto(Esqueleto id) const
{
  if (!id.valido() || id.valor >= m_esqueletos.size())
  {
    throw std::runtime_error("Gestor: Id_esqueleto invalido");
  }
  return m_esqueletos[id.valor];
}

Fuente Gestor::crear_fuente(const std::string& ruta_json, const std::string& ruta_png)
{
  // El atlas son DATOS, no color: Formulario_textura::atlas() (sin sRGB, sin mipmaps, BORDE)
  const Textura atlas = crear_textura(ruta_png, Formulario_textura::atlas());

  m_fuentes.emplace_back(ruta_json, atlas);
  return Fuente{ static_cast<std::uint32_t>(m_fuentes.size() - 1) };
}

const Datos_fuente& Gestor::obt_fuente(Fuente id) const
{
  if (!id.valido() || id.valor >= m_fuentes.size())
    throw std::runtime_error("Gestor: Id_fuente invalido");
  return m_fuentes[id.valor];
}