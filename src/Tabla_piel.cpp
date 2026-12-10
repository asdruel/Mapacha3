#include <Tabla_piel.h>
#include <assert.h>
#include <Animacion.h>
#include <Gestor.h>

Piel Tabla_piel::agregar(Esqueleto esqueleto, std::vector<Nodo> nodos)
{
  m_esqueleto.push_back(esqueleto);
  m_nodos.push_back(std::move(nodos));
  m_paleta.emplace_back();
  m_paleta_normal.emplace_back();

  assert(m_nodos.size() == m_esqueleto.size() && m_paleta.size() == m_esqueleto.size() &&
       m_paleta_normal.size() == m_esqueleto.size());

  return Piel{static_cast<std::uint32_t>(m_esqueleto.size() - 1)};
}

Esqueleto Tabla_piel::obt_esqueleto(Piel i) const
{
  assert(i.valor < m_esqueleto.size());
  return m_esqueleto[i.valor];
}

const std::vector<Nodo>& Tabla_piel::obt_nodos(Piel i) const
{
  assert(i.valor < m_esqueleto.size());
  return m_nodos[i.valor];
}

const std::vector<std::array<std::array<float, 4>, 4>>& Tabla_piel::obt_paleta(Piel i) const
{
  assert(i.valor < m_esqueleto.size());
  return m_paleta[i.valor];
}

void Tabla_piel::actualizar_paletas(const Escena& escena, const Gestor& gestor)
{
  for (std::size_t i = 0; i < m_esqueleto.size(); i++)
  {
    calcular_paleta(escena, gestor.obt_esqueleto(m_esqueleto[i]), m_nodos[i], m_paleta[i], m_paleta_normal[i]);
  }
}

const std::vector<std::array<std::array<float, 3>, 3>>& Tabla_piel::obt_paleta_normal(Piel i) const
{
  assert(i.valor < m_esqueleto.size());
  return m_paleta_normal[i.valor];
}