#include <Tabla_nodo.h>
#include <assert.h>
#include <Id.h>


std::uint32_t Tabla_nodo::agregar(std::uint32_t p)
{
  assert(p == ID_INVALIDO || p < m_padre.size());   // garantiza padre < hijo

  m_padre.push_back(p);
  m_pos.push_back({0.0f, 0.0f, 0.0f});
  m_giro.push_back({0.0f, 0.0f, 0.0f, 1.0f});
  m_escala.push_back({1.0f, 1.0f, 1.0f});
  m_matriz.push_back(Mate::matriz_identidad);
  m_sucio.push_back(1);      // nace sucio: la primera vez hay que calcular
  m_visible.push_back(1);

  m_primer_hijo.push_back(ID_INVALIDO);
  m_ultimo_hijo.push_back(ID_INVALIDO);
  m_siguiente_hermano.push_back(ID_INVALIDO);

  const std::uint32_t id = static_cast<std::uint32_t>(m_padre.size() - 1);

  // Enlaza el nodo nuevo al final de la lista de hijos de su padre
  if (p != ID_INVALIDO)
  {
    if (m_ultimo_hijo[p] == ID_INVALIDO) m_primer_hijo[p] = id;                  // es su primer hijo
    else                                 m_siguiente_hermano[m_ultimo_hijo[p]] = id;   // cuelga del último hijo
    m_ultimo_hijo[p] = id;
  }

  // Si añades una columna nueva y olvidas rellenarla aquí, esto avisa
  assert(m_pos.size() == m_padre.size() && m_giro.size() == m_padre.size() &&
         m_escala.size() == m_padre.size() && m_matriz.size() == m_padre.size() &&
         m_sucio.size() == m_padre.size() && m_visible.size() == m_padre.size() &&
         m_primer_hijo.size() == m_padre.size() && m_ultimo_hijo.size() == m_padre.size() &&
         m_siguiente_hermano.size() == m_padre.size());

  return id;
}

std::uint32_t Tabla_nodo::obt_padre(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_padre[id];
}

std::uint32_t Tabla_nodo::obt_primer_hijo(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_primer_hijo[id];
}

std::uint32_t Tabla_nodo::obt_siguiente_hermano(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_siguiente_hermano[id];
}

const std::array<std::array<float, 4>, 4>& Tabla_nodo::obt_matriz(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_matriz[id];
}

bool Tabla_nodo::obt_visibilidad(std::uint32_t id) const
{
  assert(id < m_padre.size());
  return m_visible[id] != 0;
}

void Tabla_nodo::posicionar(std::uint32_t id, const Mate::Trio& p)
{
  assert(id < m_padre.size());
  m_pos[id] = p;
  m_sucio[id] = 1;
}

void Tabla_nodo::trasladar(std::uint32_t id, const Mate::Trio& delta)
{
  assert(id < m_padre.size());
  
  m_pos[id].x += delta.x;
  m_pos[id].y += delta.y;
  m_pos[id].z += delta.z;
  m_sucio[id] = 1;
}

void Tabla_nodo::escalar(std::uint32_t id, const Mate::Trio& s)
{
  assert(id < m_padre.size());
  m_escala[id] = s;
  m_sucio[id] = 1;
}

void Tabla_nodo::orientar(std::uint32_t id, const Mate::Cuate& q)
{
  assert(id < m_padre.size());
  m_giro[id] = Mate::normalizar_q(q);
  m_sucio[id] = 1;
}

void Tabla_nodo::rotar(std::uint32_t id, const std::array<float, 3>& eje, float angulo)
{
  assert(id < m_padre.size());
  const Mate::Cuate q_nuevo = Mate::q_desde_eje(eje, angulo);
  m_giro[id] = Mate::normalizar_q(Mate::x_q_q(q_nuevo, m_giro[id]));
  m_sucio[id] = 1;
}

void Tabla_nodo::mostrar(std::uint32_t id, bool valor)
{
  assert(id < m_padre.size());
  m_visible[id] = valor ? 1 : 0;
}

void Tabla_nodo::copiar_transformacion(std::uint32_t destino, std::uint32_t origen)
{
  assert(destino < m_padre.size() && origen < m_padre.size());
  m_pos[destino]     = m_pos[origen];
  m_giro[destino]    = m_giro[origen];
  m_escala[destino]  = m_escala[origen];
  m_visible[destino] = m_visible[origen];
  m_sucio[destino]   = 1;
}

// Un solo bucle lineal, sin recursión: el padre siempre está antes que el hijo
void Tabla_nodo::actualizar_matrices()
{
  const std::uint32_t n = static_cast<std::uint32_t>(m_padre.size());

  for (std::uint32_t i = 0; i < n; i++)
  {
    const std::uint32_t p = m_padre[i];

    // Si el padre se recalculó en esta pasada, el hijo también
    if (p != ID_INVALIDO && m_sucio[p]) m_sucio[i] = 1;
    if (!m_sucio[i]) continue;

    const Mate::Trio& t = m_pos[i];
    const Mate::Trio& e = m_escala[i];

    const std::array<std::array<float, 4>, 4> local = Mate::x_m_m(Mate::obt_m_traslacion(t.x, t.y, t.z),
                          Mate::x_m_m(Mate::obt_m_rotacion(m_giro[i]),
                                      Mate::obt_m_escala(e.x, e.y, e.z)));

    m_matriz[i] = (p == ID_INVALIDO) ? local : Mate::x_m_m(m_matriz[p], local);
  }

  // Se limpia al final: los hijos miran el 'sucio' del padre durante la pasada
  for (std::uint32_t i = 0; i < n; i++) m_sucio[i] = 0;
}