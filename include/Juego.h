#pragma once

#include <string>
#include <vector>

#include <Gestor.h>     // primero: trae glad.h
#include <Animacion.h>
#include <Audio.h>
#include <Camara.h>     // trae GLFW, que debe ir después de glad
#include <Escena.h>
#include <Datos_fuente.h>
#include <Id.h>
#include <Importador.h>
#include "Selector_openGL.h"
#include "Boceto.h"

struct GLFWwindow;

// Lógica del juego: aquí viven el "setup" (iniciar) y el "draw" (actualizar).
// El motor (matrices, paletas, dibujo) se queda en main.
class Juego
{
  public:
    Juego(Gestor& gestor, Escena& escena, Camara& camara, Audio& audio, GLFWwindow* ventana);

    // Crea objetos, carga modelos, texto y audio
    void iniciar();

    // Se llama una vez por frame, ANTES de actualizar_matrices().
    // 'alto' es el alto de la ventana en píxeles; 'tamano_cambio' es true cuando
    // la ventana cambió de tamaño (y el HUD hay que recolocarlo).
    void actualizar(float dt, int alto, bool tamano_cambio);

    // Actualiza el texto de FPS del HUD
    void mostrar_fps(double fps);

  private:
    Gestor&  m_gestor;
    Escena&  m_escena;
    Camara&  m_camara;
    Audio&   m_audio;
    GLFWwindow* m_ventana;

    Fuente m_fuente;

    // Nodos y modelos que se mueven en actualizar()
    Nodo   m_ancla_camara;
    Nodo   m_ancla_camara_pos;
    Nodo   m_nucleo;
    Nodo   m_torso;
    Modelo brazo;
    Modelo sol;
    Nodo link;
    Nodo   m_robot_raiz;
    Modelo m_elipse_flat;
    Boceto m_boceto;

    // HUD
    Texto_hud m_texto_hud;
    Texto_hud m_texto_fps;
    Texto_hud m_texto_cursor;
    Malla     m_malla_fps;
    Malla     m_malla_cursor;
    Malla malla;
    std::string m_cadena_ultima_fps;
    std::string m_cadena_ultima_cursor;

    // Todas las animaciones activas (caja, zorros, robot, interpolación...)
    std::vector<Reproductor> m_reproductores;

    Voz m_voz_prueba;

    //Seleccion

    Selector_openGL m_selector;
    Nodo m_nodo_grid;
    bool m_clic_antes = false;

    Nodo m_seleccionado;
    Figura m_figura{ Boceto_figura::VACIO, 0 };
};
