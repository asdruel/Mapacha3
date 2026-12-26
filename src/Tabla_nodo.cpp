#include <Tabla_nodo.h>
#include <assert.h>
#include <Id.h>
#include <iostream>


// Tabla_nodo.cpp
Nodo Tabla_nodo::agregar(Nodo p)
{
  assert(!p.valido() || p.valor < m_padre.size());   // garantiza padre < hijo
  assert(!p.valido() || m_vivo[p.valor]);  // garantiza que no esté desconectado

  m_padre.push_back(p);
  m_pos.push_back({0.0f, 0.0f, 0.0f});
  m_giro.push_back({0.0f, 0.0f, 0.0f, 1.0f});
  m_escala.push_back({1.0f, 1.0f, 1.0f});
  m_matriz.push_back(Mate::matriz_identidad);
  m_sucio.push_back(1);
  m_visible.push_back(1);
  m_vivo.push_back(1);

  m_primer_hijo.push_back(Nodo{});
  m_ultimo_hijo.push_back(Nodo{});
  m_siguiente_hermano.push_back(Nodo{});

  const Nodo id{ static_cast<std::uint32_t>(m_padre.size() - 1) };

  // Enlaza el nodo nuevo al final de la lista de hijos de su padre
  if (p.valido())
  {
    if (!m_ultimo_hijo[p.valor].valido()) m_primer_hijo[p.valor] = id;                      // es su primer hijo
    else                                  m_siguiente_hermano[m_ultimo_hijo[p.valor].valor] = id;   // cuelga del último hijo
    m_ultimo_hijo[p.valor] = id;
  }

  assert(m_pos.size() == m_padre.size() && m_giro.size() == m_padre.size() &&
         m_escala.size() == m_padre.size() && m_matriz.size() == m_padre.size() &&
         m_sucio.size() == m_padre.size() && m_visible.size() == m_padre.size() &&
         m_primer_hijo.size() == m_padre.size() && m_ultimo_hijo.size() == m_padre.size() &&
         m_siguiente_hermano.size() == m_padre.size());

  return id;
}

Nodo Tabla_nodo::obt_raiz(Nodo id) const
{
  assert(id.valor < m_padre.size());

  while (m_padre[id.valor].valido())
    id = m_padre[id.valor];

  return id;
}

Nodo Tabla_nodo::obt_padre(Nodo id) const
{
  assert(id.valor < m_padre.size());
  return m_padre[id.valor];
}

Nodo Tabla_nodo::obt_primer_hijo(Nodo id) const
{
  assert(id.valor < m_padre.size());
  return m_primer_hijo[id.valor];
}

Nodo Tabla_nodo::obt_siguiente_hermano(Nodo id) const
{
  assert(id.valor < m_padre.size());
  return m_siguiente_hermano[id.valor];
}

const std::array<std::array<float, 4>, 4>& Tabla_nodo::obt_matriz(Nodo id) const
{
  assert(id.valor < m_padre.size());
  return m_matriz[id.valor];
}

bool Tabla_nodo::es_visible(Nodo id) const
{
  assert(id.valor < m_padre.size());
  return m_vivo[id.valor] != 0 && m_visible[id.valor] != 0;
}

void Tabla_nodo::posicionar(Nodo id, const Mate::Trio& p)
{
  assert(id.valor < m_padre.size());

  if (!comprobar_vivo(id, "POSICIONAR")) return; 

  m_pos[id.valor] = p;
  m_sucio[id.valor] = 1;
}

void Tabla_nodo::trasladar(Nodo id, const Mate::Trio& delta)
{
  assert(id.valor < m_padre.size());
  
  m_pos[id.valor].x += delta.x;
  m_pos[id.valor].y += delta.y;
  m_pos[id.valor].z += delta.z;
  m_sucio[id.valor] = 1;
}

void Tabla_nodo::escalar(Nodo id, const Mate::Trio& s)
{
  assert(id.valor < m_padre.size());
  m_escala[id.valor] = s;
  m_sucio[id.valor] = 1;
}

void Tabla_nodo::orientar(Nodo id, const Mate::Cuate& q)
{
  assert(id.valor < m_padre.size());
  m_giro[id.valor] = Mate::normalizar_q(q);
  m_sucio[id.valor] = 1;
}

void Tabla_nodo::rotar(Nodo id, const std::array<float, 3>& eje, float angulo)
{
  assert(id.valor < m_padre.size());

  if (!comprobar_vivo(id, "ROTAR")) return; 

  const Mate::Cuate q_nuevo = Mate::q_desde_eje(eje, angulo);
  m_giro[id.valor] = Mate::normalizar_q(Mate::x_q_q(q_nuevo, m_giro[id.valor]));
  m_sucio[id.valor] = 1;
}

void Tabla_nodo::mostrar(Nodo id, bool valor)
{
  assert(id.valor < m_padre.size());

  if (!comprobar_vivo(id, "MOSTRAR")) return;  // un borrado no debería reaparecer
  
  m_visible[id.valor] = valor ? 1 : 0;
}

void Tabla_nodo::copiar_transformacion(Nodo destino, Nodo origen)
{
  assert(destino.valor < m_padre.size() && origen.valor < m_padre.size());
  m_pos[destino.valor]     = m_pos[origen.valor];
  m_giro[destino.valor]    = m_giro[origen.valor];
  m_escala[destino.valor]  = m_escala[origen.valor];
  m_visible[destino.valor] = m_visible[origen.valor];
  m_sucio[destino.valor]   = 1;
}

// Un solo bucle lineal, sin recursión: el padre siempre está antes que el hijo
void Tabla_nodo::actualizar_matrices()
{
  const std::uint32_t n = static_cast<std::uint32_t>(m_padre.size());

  for (std::uint32_t i = 0; i < n; i++)
  {
    const Nodo p = m_padre[i];

    // Si el padre se recalculó en esta pasada, el hijo también
    if (p.valido() && m_sucio[p.valor]) m_sucio[i] = 1;
    if (!m_sucio[i]) continue;

    const Mate::Trio& t = m_pos[i];
    const Mate::Trio& e = m_escala[i];

    const std::array<std::array<float, 4>, 4> local = Mate::x_m_m(Mate::obt_m_traslacion(t.x, t.y, t.z),
                          Mate::x_m_m(Mate::obt_m_rotacion(m_giro[i]),
                                      Mate::obt_m_escala(e.x, e.y, e.z)));

    m_matriz[i] = p.valido() ? Mate::x_m_m(m_matriz[p.valor], local) : local;
  }

  // Se limpia al final: los hijos miran el 'sucio' del padre durante la pasada
  for (std::uint32_t i = 0; i < n; i++) m_sucio[i] = 0;
}

void Tabla_nodo::marcar_borrado(Nodo id)
{
  m_vivo[id.valor] = 0;

  for (Nodo h = m_primer_hijo[id.valor]; h.valido(); h = m_siguiente_hermano[h.valor])
    marcar_borrado(h);
}

bool Tabla_nodo::desconectar(Nodo id)
{
  assert(id.valor < m_padre.size());
  if (!comprobar_vivo(id, "DESCONECTAR")) return false;

  marcar_borrado(id);   // él y todos sus descendientes

  const Nodo p = m_padre[id.valor];
  if (!p.valido()) return true;   // es raíz: no hay nada que desconectar

  // buscar el hermano anterior
  Nodo anterior{};
  for (Nodo h = m_primer_hijo[p.valor]; h.valor != id.valor; h = m_siguiente_hermano[h.valor])
    anterior = h;

  // saltárselo en la lista: solo cambian el padre y el hermano anterior
  const Nodo siguiente = m_siguiente_hermano[id.valor];
  if (anterior.valido()) m_siguiente_hermano[anterior.valor] = siguiente;
  else                   m_primer_hijo[p.valor] = siguiente;

  if (m_ultimo_hijo[p.valor].valor == id.valor) m_ultimo_hijo[p.valor] = anterior;

  return true;
}

bool Tabla_nodo::comprobar_vivo(Nodo id, const char* operacion) const
{
  if (m_vivo[id.valor]) return true;

  std::cerr << "AVISO: " << operacion << " sobre el nodo desconectado " << id.valor << '\n';
  return false;
}