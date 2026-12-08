#include <Tabla_animacion.h>
#include <assert.h>
#include <Animacion.h>
#include <Gestor.h>

std::uint32_t Tabla_animacion::agregar(Esqueleto esqueleto, std::vector<Modelo> nodos)
{
  m_esqueleto.push_back(esqueleto);
  m_nodos.push_back(std::move(nodos));
  m_paleta.emplace_back();

  assert(m_nodos.size() == m_esqueleto.size() && m_paleta.size() == m_esqueleto.size());

  return static_cast<std::uint32_t>(m_esqueleto.size() - 1);
}

Esqueleto Tabla_animacion::esqueleto(std::uint32_t i) const
{
  assert(i < m_esqueleto.size());
  return m_esqueleto[i];
}

const std::vector<Modelo>& Tabla_animacion::nodos(std::uint32_t i) const
{
  assert(i < m_esqueleto.size());
  return m_nodos[i];
}

const std::vector<std::array<std::array<float, 4>, 4>>& Tabla_animacion::paleta(std::uint32_t i) const
{
  assert(i < m_esqueleto.size());
  return m_paleta[i];
}

void Tabla_animacion::actualizar_paletas(const Escena& escena, const Gestor& gestor)
{
  for (std::size_t i = 0; i < m_esqueleto.size(); i++)
  {
    calcular_paleta(escena, gestor.obtener_esqueleto(m_esqueleto[i]), m_nodos[i], m_paleta[i]);
  }
}