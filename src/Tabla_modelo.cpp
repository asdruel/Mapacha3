#include <Tabla_modelo.h>
#include <cassert>

Modelo Tabla_modelo::agregar(Nodo n, Malla m, Material mat, Mate::Color c, Piel piel)
{
  assert(n.valido());   // un Nodo{} inválido pediría una cantidad enorme de memoria en el resize

  const std::uint32_t k = static_cast<std::uint32_t>(m_nodo.size());

  m_nodo.push_back(n);
  m_malla.push_back(m);
  m_material.push_back(mat);
  m_tinte.push_back(c);
  m_skin.push_back(piel);

  // La columna por nodo crece cuando hace falta
  if (n.valor >= m_modelo_de_nodo.size())
  {
    m_modelo_de_nodo.resize(n.valor + 1, Modelo{});
  }

  // Regla: un nodo, un modelo
  assert(!m_modelo_de_nodo[n.valor].valido());
  m_modelo_de_nodo[n.valor] = Modelo{ k };

  // Si añades una columna nueva y olvidas rellenarla aquí, esto avisa
  assert(m_malla.size() == m_nodo.size() && m_material.size() == m_nodo.size() &&
         m_tinte.size() == m_nodo.size() && m_skin.size() == m_nodo.size());

  return Modelo{ k };
}

Nodo Tabla_modelo::obt_nodo(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_nodo[k];
}

Malla Tabla_modelo::obt_malla(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_malla[k];
}

Material Tabla_modelo::obt_material(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_material[k];
}

const Mate::Color& Tabla_modelo::obt_tinte(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_tinte[k];
}

Piel Tabla_modelo::obt_piel(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_skin[k];
}

void Tabla_modelo::tintar(Modelo id, const Mate::Color& c)
{
  assert(id.valor < m_tinte.size());
  m_tinte[id.valor] = c;
}

void Tabla_modelo::copiar_nodo(Nodo origen, Nodo destino,
                               const std::function<Piel(Piel)>& traducir_piel)
{
  if (origen.valor >= m_modelo_de_nodo.size()) return;   // el origen nunca tuvo dibujo

  const Modelo m = m_modelo_de_nodo[origen.valor];
  if (!m.valido()) return;                               // el origen no tiene dibujo
  const std::uint32_t k = m.valor;

  // Se copian por valor ANTES de llamar a agregar: el push_back puede reubicar los vectores
  const Malla         malla    = m_malla[k];
  const Material      material = m_material[k];
  const Mate::Color   tinte    = m_tinte[k];
  const Piel piel     = traducir_piel(m_skin[k]);

  agregar(destino, malla, material, tinte, piel);
}