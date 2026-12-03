#include <Reproductor.h>

#include <cmath>
#include <utility>
#include <Clip_animacion.h>
#include <Escena.h>
#include <Gestor.h>
#include <Muestreo.h>

Reproductor::Reproductor(Animacion c, std::vector<Modelo> n)
  : clip(c), nodos(std::move(n))
{
}

void Reproductor::reproducir() { activo = true; }

void Reproductor::pausar() { activo = false; }

void Reproductor::detener()
{
  activo = false;
  tiempo = 0.0f;
}

void Reproductor::actualizar(float dt, Escena& escena, const Gestor& gestor)
{
  if (!clip.valido()) return;

  const Clip_animacion& datos = gestor.obtener_animacion(clip);

  if (activo)
  {
    tiempo += dt * velocidad;

    if (datos.duracion > 0.0f)
    {
      if (bucle)
      {
        tiempo = std::fmod(tiempo, datos.duracion);
        if (tiempo < 0.0f) tiempo += datos.duracion;   // velocidad negativa
      }
      else if (tiempo >= datos.duracion)
      {
        tiempo = datos.duracion;
        activo = false;                                // llegó al final: se detiene ahí
      }
      else if (tiempo < 0.0f)
      {
        tiempo = 0.0f;
        activo = false;
      }
    }
    else
    {
      tiempo = 0.0f;
    }
  }

  // Se escribe también en pausa: así definir_tiempo() se refleja en la escena
  for (const Canal_animacion& canal : datos.canales)
  {
    if (canal.nodo_local >= nodos.size()) continue;

    const Modelo nodo = nodos[canal.nodo_local];
    if (!nodo.valido()) continue;

    switch (canal.propiedad)
    {
      case Propiedad_canal::TRASLACION:
        escena.posicionar(nodo, Muestreo::muestrear_trio(canal, tiempo));
        break;
      case Propiedad_canal::ESCALA:
        escena.escalar(nodo, Muestreo::muestrear_trio(canal, tiempo));
        break;
      case Propiedad_canal::ROTACION:
        escena.orientar(nodo, Muestreo::muestrear_cuate(canal, tiempo));
        break;
    }
  }
}