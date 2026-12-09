#include <lib/glad/glad.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <string>

#include <Audio.h>
#include <Camara.h>
#include <Escena.h>
#include <Gestor.h>
#include <Juego.h>
#include <Matematica.h>
#include <Renderizador_openGL.h>
#include <Shader_openGL.h>

static int pantalla_x = 1200;
static int pantalla_y = 600;
static float aspecto = static_cast<float>(pantalla_x) / static_cast<float>(pantalla_y);
static bool tamano_cambio = true;   // true al inicio: coloca el HUD la primera vez

static void al_cambiar_tamano(GLFWwindow*, int ancho, int alto)
{
  if (alto == 0) return;   // ventana minimizada
  pantalla_x = ancho;
  pantalla_y = alto;
  aspecto = static_cast<float>(pantalla_x) / static_cast<float>(pantalla_y);
  glViewport(0, 0, ancho, alto);
  tamano_cambio = true;
}

static void al_pulsar_tecla(GLFWwindow*, int, int, int, int)
{
}

int main()
{
  // 1. GLFW
  if (!glfwInit())
  {
    std::cerr << "No se pudo iniciar GLFW\n";
    return -1;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

  GLFWwindow* ventana = glfwCreateWindow(pantalla_x, pantalla_y, "Motor grafico", nullptr, nullptr);
  if (!ventana)
  {
    std::cerr << "No se pudo crear la ventana\n";
    glfwTerminate();
    return -1;
  }

  glfwSetWindowPos(ventana, 100, 100);
  glfwShowWindow(ventana);
  glfwMakeContextCurrent(ventana);

  // 2. GLAD
  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
  {
    std::cerr << "No se pudo cargar GLAD\n";
    glfwTerminate();
    return -1;
  }

  glfwSetFramebufferSizeCallback(ventana, al_cambiar_tamano);
  glfwSetKeyCallback(ventana, al_pulsar_tecla);
  glfwSwapInterval(1);

  // 3. Recursos y bucle (el bloque destruye todo ANTES de glfwTerminate)
  try
  {
    Shader_openGL shader("shaders/principal.glsl");
    Shader_openGL shader_texto("shaders/texto.glsl");
    Gestor gestor;
    Escena escena;
    Renderizador_openGL renderizador;
    Camara camara;
    Audio audio;
    Juego juego(gestor, escena, camara, audio, ventana);   // va al final: se destruye primero

    shader.activar();
    shader.enviar_v3("u_luz_dir", Mate::normalizar({0.5f, 0.8f, 0.6f}));

    juego.iniciar();

    double tiempo_anterior = glfwGetTime();
    double tiempo_fps = 0.0;
    int contador = 0;

    while (!glfwWindowShouldClose(ventana))
    {
      glfwPollEvents();
      if (glfwGetKey(ventana, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(ventana, GLFW_TRUE);

      // Delta time
      const double tiempo_ahora = glfwGetTime();
      const float dt = static_cast<float>(tiempo_ahora - tiempo_anterior);
      tiempo_anterior = tiempo_ahora;

      // Contador de FPS (cada 0.1 s)
      contador++;
      const double diferencia = tiempo_ahora - tiempo_fps;
      if (diferencia > 1.0 / 10.0)
      {
        const double fps = contador / diferencia;
        const double ms  = (diferencia / contador) * 1000.0;

        const std::string titulo = "Mi mundo virtual: " + std::to_string(fps) + " FPS  ------  " +
                                   std::to_string(ms) + " ms  ------  " +
                                   std::to_string(escena.obt_modelos().obt_cantidad()) + " items";
        glfwSetWindowTitle(ventana, titulo.c_str());

        juego.mostrar_fps(fps);

        tiempo_fps = tiempo_ahora;
        contador = 0;
      }

      // Lógica del juego
      juego.actualizar(dt, pantalla_y, tamano_cambio);
      tamano_cambio = false;

      // Motor: matrices, paletas y dibujo
      const auto vp = Mate::x_m_m(camara.obtener_proyeccion(aspecto), camara.obtener_vista());

      escena.actualizar_matrices();
      escena.actualizar_paletas(gestor);
      renderizador.dibujar(escena, gestor, shader, shader_texto, vp,
                           static_cast<float>(pantalla_x), static_cast<float>(pantalla_y));

      glfwSwapBuffers(ventana);
    }
  }
  catch (const std::exception& e)
  {
    std::cerr << "Error: " << e.what() << "\n";
  }

  glfwDestroyWindow(ventana);
  glfwTerminate();
  return 0;
}