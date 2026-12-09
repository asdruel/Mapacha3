#include <Tabla_texto.h>
#include <cassert>

Texto Tabla_texto::agregar(Nodo n, Malla m, Fuente f, Mate::Color c)
{
  assert(n.valido());   // un Nodo{} inválido pediría una cantidad enorme de memoria en el resize

  const std::uint32_t k = static_cast<std::uint32_t>(m_nodo.size());

  m_nodo.push_back(n);
  m_malla.push_back(m);
  m_fuente.push_back(f);
  m_color.push_back(c);

  // La columna por nodo crece cuando hace falta
  if (n.valor >= m_texto_de_nodo.size())
  {
    m_texto_de_nodo.resize(n.valor + 1, Texto{});
  }

  // Regla: un nodo, un texto
  assert(!m_texto_de_nodo[n.valor].valido());
  m_texto_de_nodo[n.valor] = Texto{ k };

  assert(m_malla.size() == m_nodo.size() && m_fuente.size() == m_nodo.size() &&
         m_color.size() == m_nodo.size());

  return Texto{ k };
}

Nodo Tabla_texto::obt_nodo(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_nodo[k];
}

Malla Tabla_texto::obt_malla(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_malla[k];
}

Fuente Tabla_texto::obt_fuente(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_fuente[k];
}

const Mate::Color& Tabla_texto::obt_color(std::size_t k) const
{
  assert(k < m_nodo.size());
  return m_color[k];
}

void Tabla_texto::tintar(Texto id, const Mate::Color& c)
{
  assert(id.valor < m_color.size());
  m_color[id.valor] = c;
}

void Tabla_texto::copiar_nodo(Nodo origen, Nodo destino)
{
  if (origen.valor >= m_texto_de_nodo.size()) return;   // el origen nunca tuvo texto

  const Texto t = m_texto_de_nodo[origen.valor];
  if (!t.valido()) return;                              // el origen no tiene texto

  // Por valor ANTES de llamar a agregar: el push_back puede reubicar los vectores
  const Malla       malla  = m_malla[t.valor];
  const Fuente      fuente = m_fuente[t.valor];
  const Mate::Color color  = m_color[t.valor];

  agregar(destino, malla, fuente, color);
}