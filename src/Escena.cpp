#include <Escena.h>
#include <cassert>

// ===============================================================
// Tabla_nodo
// ===============================================================
std::uint32_t Tabla_nodo::agregar(std::uint32_t p)
{
  assert(p == ID_INVALIDO || p < padre.size());   // garantiza padre < hijo

  padre.push_back(p);
  pos.push_back({0.0f, 0.0f, 0.0f});
  giro.push_back({0.0f, 0.0f, 0.0f, 1.0f});
  escala.push_back({1.0f, 1.0f, 1.0f});
  matriz.push_back(Mate::matriz_identidad);
  sucio.push_back(1);      // nace sucio: la primera vez hay que calcular
  visible.push_back(1);

  return static_cast<std::uint32_t>(padre.size() - 1);
}

void Tabla_nodo::posicionar(std::uint32_t id, float x, float y, float z)
{
  pos[id] = { x, y, z };
  sucio[id] = 1;
}

void Tabla_nodo::escalar(std::uint32_t id, float sx, float sy, float sz)
{
  escala[id] = { sx, sy, sz };
  sucio[id] = 1;
}

void Tabla_nodo::orientar(std::uint32_t id, const Mate::Cuate& q)
{
  giro[id] = Mate::normalizar_q(q);
  sucio[id] = 1;
}

void Tabla_nodo::rotar(std::uint32_t id, const std::array<float, 3>& eje, float angulo)
{
  const Mate::Cuate q_nuevo = Mate::q_desde_eje(eje, angulo);
  giro[id] = Mate::normalizar_q(Mate::x_q_q(q_nuevo, giro[id]));
  sucio[id] = 1;
}

// ===============================================================
// Tabla_dibujo
// ===============================================================
void Tabla_dibujo::agregar(std::uint32_t n, Malla m, Material mat, std::array<float, 4> t)
{
  nodo.push_back(n);
  malla.push_back(m);
  material.push_back(mat);
  tinte.push_back(t);
}

// ===============================================================
// Escena: creación
// ===============================================================
Modelo Escena::crear_nodo(Modelo padre)
{
  return Modelo{ nodos.agregar(padre.valor) };   // padre.valor ya es ID_INVALIDO si no hay padre
}

Modelo Escena::crear_modelo(Malla malla, Modelo padre, Material material)
{
  const Modelo id = crear_nodo(padre);
  mallas.agregar(id.valor, malla, material);
  return id;
}

Modelo Escena::crear_texto(Malla malla, Material material, Modelo padre)
{
  const Modelo id = crear_nodo(padre);
  textos.agregar(id.valor, malla, material);
  return id;
}

Modelo Escena::crear_texto_hud(Malla malla, Material material, Modelo padre)
{
  const Modelo id = crear_nodo(padre);
  textos_hud.agregar(id.valor, malla, material);
  return id;
}

void Escena::tinturar(Modelo id, float r, float g, float b, float a)
{
  for (Tabla_dibujo* t : { &mallas, &textos, &textos_hud })
  {
    for (std::size_t k = 0; k < t->nodo.size(); k++)
    {
      if (t->nodo[k] == id.valor) t->tinte[k] = { r, g, b, a };
    }
  }
}

// ===============================================================
// Clonar: el padre se deduce de la columna 'padre' (costo único, al clonar)
// ===============================================================
void Escena::copiar_entradas(Tabla_dibujo& tabla, std::uint32_t origen, std::uint32_t destino)
{
  const std::size_t cantidad = tabla.nodo.size();   // las entradas nuevas no se vuelven a visitar

  for (std::size_t k = 0; k < cantidad; k++)
  {
    if (tabla.nodo[k] == origen)
      tabla.agregar(destino, tabla.malla[k], tabla.material[k], tabla.tinte[k]);
  }
}

Modelo Escena::clonar(Modelo origen, Modelo padre)
{
  const std::uint32_t o = origen.valor;
  const std::uint32_t cantidad_inicial = static_cast<std::uint32_t>(nodos.padre.size());

  const Modelo copia = crear_nodo(padre);
  const std::uint32_t c = copia.valor;

  nodos.pos[c]     = nodos.pos[o];
  nodos.giro[c]    = nodos.giro[o];
  nodos.escala[c]  = nodos.escala[o];
  nodos.visible[c] = nodos.visible[o];

  copiar_entradas(mallas, o, c);
  copiar_entradas(textos, o, c);
  copiar_entradas(textos_hud, o, c);

  // Los hijos del origen siempre tienen id mayor y existían antes de clonar
  for (std::uint32_t i = o + 1; i < cantidad_inicial; i++)
  {
    if (nodos.padre[i] == o) clonar(Modelo{ i }, copia);
  }
  return copia;
}

// ===============================================================
// Pasada de matrices: un solo bucle lineal, sin recursión
// ===============================================================
void Escena::actualizar_matrices()
{
  const std::uint32_t n = static_cast<std::uint32_t>(nodos.padre.size());

  for (std::uint32_t i = 0; i < n; i++)
  {
    const std::uint32_t p = nodos.padre[i];

    // Si el padre se recalculó en esta pasada, el hijo también
    if (p != ID_INVALIDO && nodos.sucio[p]) nodos.sucio[i] = 1;
    if (!nodos.sucio[i]) continue;

    const Mate::Trio& t = nodos.pos[i];
    const Mate::Trio& e = nodos.escala[i];

    const Matriz4 local = Mate::x_m_m(Mate::obtener_m_traslacion(t.x, t.y, t.z),
                          Mate::x_m_m(Mate::obtener_m_rotacion(nodos.giro[i]),
                                      Mate::obtener_m_escala(e.x, e.y, e.z)));

    nodos.matriz[i] = (p == ID_INVALIDO) ? local : Mate::x_m_m(nodos.matriz[p], local);
  }

  // Se limpia al final: los hijos miran el 'sucio' del padre durante la pasada
  for (std::uint32_t i = 0; i < n; i++) nodos.sucio[i] = 0;
}