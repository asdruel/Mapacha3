#pragma once

#include <vector>
#include "Id.h"

class Gestor;
class Escena;

// Estado de reproducción de UNA instancia animada.
// El clip (datos) vive en el Gestor y se comparte; aquí solo está lo propio
// de cada instancia: qué nodos mueve, en qué tiempo va y a qué velocidad.
class Reproductor
{
  public:
    // 'nodos' traduce el índice de nodo glTF (nodo_local de cada canal)
    // al Modelo concreto de esta instancia (Modelo_importado::nodos).
    Reproductor(Animacion clip, std::vector<Modelo> nodos);

    void reproducir();    // reanuda (no cambia el tiempo)
    void pausar();        // congela en el tiempo actual
    void detener();       // pausa y vuelve al tiempo 0

    void definir_bucle(bool valor)  { bucle = valor; }
    void definir_velocidad(float v) { velocidad = v; }
    void definir_tiempo(float t)    { tiempo = t; }

    float obtener_tiempo() const { return tiempo; }
    bool  esta_activo() const    { return activo; }

    // Avanza 'dt' segundos, muestrea el clip y escribe posición, giro y escala
    // en los nodos de la escena. Llamar ANTES de escena.actualizar_matrices().
    void actualizar(float dt, Escena& escena, const Gestor& gestor);

  private:
    Animacion clip;
    std::vector<Modelo> nodos;
    float tiempo    = 0.0f;
    float velocidad = 1.0f;
    bool  bucle     = true;
    bool  activo    = true;
};