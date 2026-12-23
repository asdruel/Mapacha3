#pragma once

#include <GLFW/glfw3.h>
#include <Matematica.h>

class Camara 
{
  private:
    // Estado
    Mate::Trio pos;   
    Mate::Trio giro;    
  
    // Lente
    float angulo_vision;
    float plano_cerca;
    float plano_lejos;
  
  public:
  
    Camara();
  
    // Control
    void mover_relativo(float adelante, float lado, bool volando);
    void girar_x_acumulado(float gx);
    void girar_y_acumulado(float gy);

    void procesar_teclado(GLFWwindow* ventana, float deltaTime);

    Mate::Trio obt_pos() const { return pos; }
    Mate::Trio obt_giro() const { return giro; }
    float obt_angulo_vision() const { return angulo_vision; }
  
    // Salida
    std::array<std::array<float, 4>, 4> obt_vista() const;
    std::array<std::array<float, 4>, 4> obt_proyeccion(float aspecto) const;
};
