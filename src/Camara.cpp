#include <Camara.h>
#include "Matematica.h"
#include <cmath>


Camara::Camara() 
  : pos({0.0f, 2.0f, 5.0f}), giro({0.0f, 0.0f, 0.0f}), angulo_vision(Mate::PI / 3.0f), plano_cerca(0.1f), plano_lejos(100.0f)
{

}

void Camara::mover_relativo(float adelante, float lado, bool volando) 
{
  std::array<std::array<float, 4>, 4> rot = Mate::obt_m_rotacionY(giro.y);

  if (volando)
  { 
    rot = Mate::x_m_m(rot, Mate::obt_m_rotacionX(giro.x));
  }

  std::array<float, 4> paso = Mate::x_m_v(rot, {lado, 0, adelante, 0});

  pos.x += paso[0];
  pos.y += paso[1];
  pos.z += paso[2];
}

void Camara::girar_x_acumulado(float gx) 
{
  giro.x += gx;

  if (giro.x >  Mate::PI/2.0f) giro.x =  Mate::PI/2.0f;
  if (giro.x < -Mate::PI/2.0f) giro.x = -Mate::PI/2.0f;
}

void Camara::girar_y_acumulado(float gy) 
{
  giro.y += gy;
}


std::array<std::array<float, 4>, 4> Camara::obt_vista() const 
{
  std::array<std::array<float, 4>, 4> vista = Mate::obt_m_traslacion(-pos.x, -pos.y, -pos.z);
  vista = Mate::x_m_m(Mate::obt_m_rotacionY(-giro.y), vista);
  vista = Mate::x_m_m(Mate::obt_m_rotacionX(-giro.x), vista);
  return vista;
}

std::array<std::array<float, 4>, 4> Camara::obt_proyeccion(float aspecto) const 
{
  return Mate::obt_m_proyeccion(angulo_vision, aspecto, plano_cerca, plano_lejos);
}

/*
std::array<std::array<float, 4>, 4> lookAt(std::array<float, 3> posicion, std::array<float, 3> puntoQueMiro, std::array<float, 3> arriba) {

  std::array<float, 3> adelante = Mate::normalizar({ puntoQueMiro[0] - posicion[0], puntoQueMiro[1] - posicion[1], puntoQueMiro[2] - posicion[2] });
  std::array<float, 3> derecha = Mate::normalizar(Mate::x_cruz(arriba, adelante));
  std::array<float, 3> arriba_relativo  = Mate::x_cruz(adelante, derecha);


  return {{
    { derecha[0],         derecha[1],         derecha[2],         -Mate::x_punto(derecha, posicion) },
    { arriba_relativo[0], arriba_relativo[1], arriba_relativo[2], -Mate::x_punto(arriba_relativo, posicion) },
    { adelante[0],        adelante[1],        adelante[2],        -Mate::x_punto(adelante, posicion) },
    { 0,                  0,                  0,                   1 }
  }};
}

std::array<std::array<float, 4>, 4> Camara::obtener_vista() const 
{
  std::array<float, 3> posicion = { pos.x, pos.y, pos.z };
  std::array<float, 3> arriba = { 0.0f, 1.0f, 0.0f }; 

  std::array<float, 3> adelante = { std::sin(giro.y) * std::cos(-giro.x), std::sin(-giro.x), std::cos(giro.y) * std::cos(-giro.x)};

  std::array<float, 3> puntoQueMiro = { posicion[0] + adelante[0], posicion[1] + adelante[1], posicion[2] + adelante[2]};
  
  return lookAt(posicion, puntoQueMiro, arriba);
}
*/

void Camara::procesar_teclado(GLFWwindow *ventana, float deltaTime)
{
    const float vel_t = 0.05f * 60.0f * deltaTime;
    const float vel_g = 0.01f * 60.0f * deltaTime;

    if (glfwGetKey(ventana, GLFW_KEY_LEFT) == GLFW_PRESS)
    {
      girar_y_acumulado(vel_g);
    }
    if (glfwGetKey(ventana, GLFW_KEY_RIGHT) == GLFW_PRESS)
    {
      girar_y_acumulado(-vel_g);
    }
    if (glfwGetKey(ventana, GLFW_KEY_UP) == GLFW_PRESS)
    {
      girar_x_acumulado(vel_g);
    }
    if (glfwGetKey(ventana, GLFW_KEY_DOWN) == GLFW_PRESS)
    {
      girar_x_acumulado(-vel_g);
    }


    float adelante = 0.0f;
    float lado = 0.0f;
    bool volando = false;

    if (glfwGetKey(ventana, GLFW_KEY_W) == GLFW_PRESS){ adelante -= 1.0f;}
    if (glfwGetKey(ventana, GLFW_KEY_S) == GLFW_PRESS){ adelante += 1.0f;}
    if (glfwGetKey(ventana, GLFW_KEY_D) == GLFW_PRESS){ lado += 1.0f;}
    if (glfwGetKey(ventana, GLFW_KEY_A) == GLFW_PRESS){ lado -= 1.0f;}

    // T y G: avanzar y retroceder siguiendo hacia donde mira la cámara (modo vuelo)
    if (glfwGetKey(ventana, GLFW_KEY_T) == GLFW_PRESS){ adelante -= 1.0f; volando = true; }
    if (glfwGetKey(ventana, GLFW_KEY_G) == GLFW_PRESS){ adelante += 1.0f; volando = true; }

    if(adelante != 0 || lado != 0)
    {
      const float largo = std::sqrt(adelante * adelante + lado * lado);
      adelante /= largo;
      lado /= largo;
      mover_relativo(adelante * vel_t, lado * vel_t, volando);
    }


    /*  
    if (glfwGetKey(ventana, GLFW_KEY_T) == GLFW_PRESS)
    {
      mover_relativo( vel_t, 0, true);
    }
    if (glfwGetKey(ventana, GLFW_KEY_G) == GLFW_PRESS)
    {
      mover_relativo(-vel_t, 0, true);
    }

    if (glfwGetKey(ventana, GLFW_KEY_W) == GLFW_PRESS)
    {
      mover_relativo( vel_t, 0, false);
    }
    if (glfwGetKey(ventana, GLFW_KEY_S) == GLFW_PRESS)
    {
      mover_relativo(-vel_t, 0, false);
    }
    if (glfwGetKey(ventana, GLFW_KEY_D) == GLFW_PRESS)
    {
      mover_relativo(0,  vel_t, false);
    }
    if (glfwGetKey(ventana, GLFW_KEY_A) == GLFW_PRESS)
    {
      mover_relativo(0, -vel_t, false);
    }
    */





}