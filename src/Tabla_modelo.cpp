#include <Tabla_modelo.h>
#include <assert.h>

void Tabla_modelo::agregar(std::uint32_t n, Malla m, Material mat, Mate::Color c, std::uint32_t skin)
{
  const std::uint32_t k = static_cast<std::uint32_t>(m_nodo.size());   // número de la entrada nueva

  m_nodo.push_back(n);
  m_malla.push_back(m);
  m_material.push_back(mat);
  m_tinte.push_back(c);
  m_skin.push_back(skin);
  m_siguiente_entrada.push_back(ID_INVALIDO);   // la entrada nace sin "siguiente"

  // Las columnas por nodo crecen cuando hace falta
  if (n >= m_primera_entrada.size())
  {
    m_primera_entrada.resize(n + 1, ID_INVALIDO);
    m_ultima_entrada.resize(n + 1, ID_INVALIDO);
  }

  // Enlaza la entrada nueva al final de la lista de entradas de su nodo
  if (m_ultima_entrada[n] == ID_INVALIDO) m_primera_entrada[n] = k;               // primera entrada del nodo
  else                                    m_siguiente_entrada[m_ultima_entrada[n]] = k;   // cuelga de la última
  m_ultima_entrada[n] = k;

  // Si añades una columna nueva y olvidas rellenarla aquí, esto avisa
  assert(m_malla.size() == m_nodo.size() && m_material.size() == m_nodo.size() &&
         m_tinte.size() == m_nodo.size() && m_skin.size() == m_nodo.size() &&
         m_siguiente_entrada.size() == m_nodo.size());
}

std::uint32_t Tabla_modelo::obt_nodo(std::size_t k) const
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

std::uint32_t Tabla_modelo::obt_piel(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_skin[k];
}

void Tabla_modelo::tintar_nodo(std::uint32_t nodo_id, const Mate::Color& c)
{
  if (nodo_id >= m_primera_entrada.size()) return;   // este nodo nunca tuvo dibujos

  for (std::uint32_t k = m_primera_entrada[nodo_id]; k != ID_INVALIDO; k = m_siguiente_entrada[k])
  {
    m_tinte[k] = c;
  }
}

void Tabla_modelo::copiar_nodo(std::uint32_t origen, std::uint32_t destino,
                               const std::function<std::uint32_t(std::uint32_t)>& traducir_skin)
{
  if (origen >= m_primera_entrada.size()) return;   // el origen nunca tuvo dibujos

  // Protección: si origen == destino, las entradas nuevas se añadirían a esta misma cadena
  const std::uint32_t tope = m_ultima_entrada[origen];
  if (tope == ID_INVALIDO) return;   // el origen no tiene entradas

  for (std::uint32_t k = m_primera_entrada[origen]; ; k = m_siguiente_entrada[k])
  {
    // Los argumentos se copian antes de entrar a agregar, así que el push_back no los invalida
    agregar(destino, m_malla[k], m_material[k], m_tinte[k], traducir_skin(m_skin[k]));
    if (k == tope) break;
  }
}
