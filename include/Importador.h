#pragma once

#include <string>
#include "Id.h"

class Gestor;   // el include real va en Importador.cpp
class Escena;

// Importador de modelos glTF 2.0 (.gltf y .glb).
// No guarda estado entre llamadas: por eso es un namespace y no una clase.
namespace Importador
{
  // Carga un modelo y lo deja dentro de 'escena'.
  //
  //  - Crea un Modelo raíz vacío (hijo de 'padre' si se indica) y devuelve su id.
  //    Mover, rotar o escalar ese Modelo mueve el objeto completo.
  //  - Cada nodo glTF pasa a ser un Modelo con su transformación (T, R, S).
  //  - Una malla con 1 primitiva vive en el propio nodo.
  //    Una malla con varias primitivas crea un Modelo hijo por cada primitiva.
  //  - Las texturas, mallas y materiales se registran en el Gestor
  //    (sin duplicar: una imagen o una primitiva compartida se crea una sola vez).
  //
  // Política de errores:
  //  - Fallo de un recurso (archivo, buffer, imagen, índice fuera de rango,
  //    extensión obligatoria no soportada...) => lanza std::runtime_error
  //    con ruta, elemento e índice. Antes de lanzar imprime el resumen de avisos.
  //  - Cosas que se ignoran sin romper el resultado (skins, morph targets,
  //    tangentes, mapas normal/metálico, alpha...) => aviso por std::cerr y sigue.
  //
  // Nota: si falla a la mitad, lo ya creado en 'gestor' y 'escena' no se deshace.
  Modelo cargar_gltf(const std::string& ruta, Gestor& gestor, Escena& escena, Modelo padre = Modelo{});
}