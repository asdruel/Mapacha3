#include <Datos_esqueleto.h>

#include <Escena.h>
#include <Matematica.h>

void calcular_paleta(const Escena& escena, const Datos_esqueleto& esqueleto,
                     const std::vector<Modelo>& nodos_instancia,
                     std::vector<std::array<std::array<float, 4>, 4>>& paleta)
{
  const std::size_t cantidad = esqueleto.huesos.size();
  paleta.resize(cantidad);

  for (std::size_t k = 0; k < cantidad; k++)
  {
    const std::uint32_t nodo_gltf = esqueleto.huesos[k];

    if (nodo_gltf >= nodos_instancia.size() || !nodos_instancia[nodo_gltf].valido())
    {
      paleta[k] = Mate::matriz_identidad;
      continue;
    }

    paleta[k] = Mate::x_m_m(escena.matriz(nodos_instancia[nodo_gltf]), esqueleto.ibm[k]);
  }
}