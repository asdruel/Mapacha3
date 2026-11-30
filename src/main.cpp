#include <lib/glad/glad.h>
#include <GLFW/glfw3.h>

#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <Camara.h>
#include <Forma.h>
#include <Fuente.h>
#include <Matematica.h>
#include <Shader_openGL.h>
#include <Importador.h>
#include <Gestor.h>
#include <Escena.h>
#include <Renderizador.h>

static int pantalla_x = 1200;
static int pantalla_y = 600;
float aspecto = static_cast<float>(pantalla_x) / static_cast<float>(pantalla_y);
static int teclado = 0;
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

static void al_pulsar_tecla(GLFWwindow*, int, int, int accion, int)
{
  if (accion == GLFW_PRESS)
  {
    teclado++;
  }
  else if (accion == GLFW_RELEASE && teclado > 0)
  {
    teclado--;
  }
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

  GLFWwindow* ventana = glfwCreateWindow(pantalla_x, pantalla_y, "Motor grafico", nullptr, nullptr);
  if (!ventana)
  {
    std::cerr << "No se pudo crear la ventana\n";
    glfwTerminate();
    return -1;
  }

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
  //glfwSwapInterval(1);

  // 3. Recursos y bucle (el bloque destruye todo ANTES de glfwTerminate)
  try
  {
    Shader_openGL shader("shaders/principal.glsl");
    Shader_openGL shader_texto("shaders/texto.glsl");
    Gestor gestor;
    Escena escena;
    Renderizador renderizador;
    Camara camara;

    shader.activar();
    shader.enviar_v3("u_luz_dir", Mate::normalizar({0.5f, 0.8f, 0.6f}));

    // --- Elipses ---
    Malla id_elipse_smooth = Forma::crear_elipse_smooth(3.0f, 1.0f, 1.0f, 32, 16, gestor);
    Malla id_elipse_flat   = Forma::crear_elipse_flat(3.0f, 1.0f, 1.0f, 32, 16, gestor);

    Modelo elipse_smooth = escena.crear_modelo(id_elipse_smooth);
    escena.nodos.posicionar(elipse_smooth.valor, -5.0f, 0.0f, -5.0f);
    escena.tinturar(elipse_smooth, 1.0f, 0.0f, 0.0f, 1.0f);

    Modelo elipse_flat = escena.crear_modelo(id_elipse_flat);
    escena.nodos.posicionar(elipse_flat.valor, 5.0f, 0.0f, -5.0f);
    escena.tinturar(elipse_flat, 0.0f, 1.0f, 0.0f, 1.0f);

    // --- Elipse con textura de madera ---
    Textura madera = gestor.crear_textura("texturas/madera.png");
    Datos_material datos_madera;
    datos_madera.agregar_textura_color(madera);
    Material material_madera = gestor.crear_material(datos_madera);

    Modelo elipse_textura = escena.crear_modelo(id_elipse_flat, Modelo{}, material_madera);
    escena.nodos.posicionar(elipse_textura.valor, 0.0f, 0.0f, -10.0f);

    // --- Jerarquía: nucleo -> torso -> brazos ---
    Modelo nucleo = escena.crear_nodo();
    Modelo torso  = escena.crear_nodo(nucleo);
    Modelo brazo  = escena.crear_modelo(id_elipse_flat, torso);
    Modelo brazo2 = escena.crear_modelo(id_elipse_flat, torso);

    escena.tinturar(brazo, 0, 0, 1, 1);
    escena.tinturar(brazo2, 0, 0, 1, 1);

    escena.nodos.posicionar(torso.valor, -20, 0, -30);
    escena.nodos.posicionar(brazo.valor, 8, 0, 0);
    escena.nodos.posicionar(brazo2.valor, -8, 0, 0);

    // --- Cuervo ---
    Modelo cuervo = Importador::cargar_gltf("modelos/crow/scene.gltf", gestor, escena);
    escena.nodos.escalar(cuervo.valor, 0.2f, 0.2f, 0.2f);

    // --- 400 esferas ---
    const int lado2 = 20;
    Malla malla_prueba = Forma::crear_elipse_smooth(0.5f, 0.5f, 0.5f, 16, 8, gestor);

    for (int i = 0; i < lado2; i++)
    {
      for (int j = 0; j < lado2; j++)
      {
        Modelo m = escena.crear_modelo(malla_prueba);
        escena.nodos.posicionar(m.valor, i * 2.0f, 5.0f, -20.0f - j * 2.0f);
        escena.tinturar(m, i / (float)lado2, j / (float)lado2, 0.5f, 1.0f);
      }
    }

    // --- Link y sus 100 copias ---
    Modelo link = Importador::cargar_gltf("modelos/link/scene.gltf", gestor, escena);
    escena.nodos.escalar(link.valor, 0.2f, 0.2f, 0.2f);

    const int lado = 10;
    for (int i = 0; i < lado; i++)
    {
      for (int j = 0; j < lado; j++)
      {
        Modelo copia = (i == 0 && j == 0) ? link : escena.clonar(link);
        escena.nodos.posicionar(copia.valor, i * 6.0f, 0.0f, -20.0f - j * 6.0f);
      }
    }

    // --- Texto ---
    Fuente fuente("fuentes/unispace.json", "fuentes/unispace.png", gestor);

    // Texto 3D en el mundo
    Malla malla_hola = fuente.crear_malla_texto("Hola mundo", 1.0f, gestor);
    Modelo texto = escena.crear_texto(malla_hola, fuente.obtener_material());
    escena.nodos.posicionar(texto.valor, -3.0f, 2.0f, 0.0f);
    escena.tinturar(texto, 1.0f, 1.0f, 0.0f, 1.0f);

    // Texto HUD fijo
    Malla malla_hud = fuente.crear_malla_texto("Hola HUD", 24.0f, gestor);
    Modelo texto_hud = escena.crear_texto_hud(malla_hud, fuente.obtener_material());

    // Texto HUD que cambia (FPS)
    Malla malla_fps = fuente.crear_malla_texto_dinamico(32, gestor);
    Modelo texto_fps = escena.crear_texto_hud(malla_fps, fuente.obtener_material());
    std::string ultimo_fps;

    //----------------------------------------------------------------------------------------------
    double tiempo_anterior = glfwGetTime();

    double crntTime = 0;
    double prevTime = 0;
    double timeDiff = 0;
    int counter = 0;
    std::string newTitle;

    while (!glfwWindowShouldClose(ventana))
    {
      glfwPollEvents();
      if (glfwGetKey(ventana, GLFW_KEY_ESCAPE) == GLFW_PRESS)
      {
        glfwSetWindowShouldClose(ventana, GLFW_TRUE);
      }

      // Contador de FPS
      crntTime = glfwGetTime();
      timeDiff = crntTime - prevTime;
      counter++;

      if (timeDiff > 1.0 / 10.0)
      {
        const double fps = counter / timeDiff;   // se calcula ANTES de reiniciar el contador
        const double ms  = (timeDiff / counter) * 1000.0;

        newTitle = "Mi mundo virtual: " + std::to_string(fps) + " FPS  ------  " +
                   std::to_string(ms) + " ms  ------  " +
                   std::to_string(escena.mallas.nodo.size()) + " items";
        glfwSetWindowTitle(ventana, newTitle.c_str());

        // Texto HUD de FPS: solo se actualiza si el texto cambió
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%.0f FPS", fps);
        if (ultimo_fps != buffer)
        {
          ultimo_fps = buffer;
          fuente.actualizar_malla_texto(malla_fps, ultimo_fps, 24.0f, gestor);
        }

        prevTime = crntTime;
        counter = 0;
      }

      double tiempo_ahora = glfwGetTime();
      float dt = static_cast<float>(tiempo_ahora - tiempo_anterior);
      tiempo_anterior = tiempo_ahora;

      if (teclado > 0)
      {
        camara.procesar_teclado(ventana, dt);
      }

      // Anclaje del HUD: se reposiciona solo al cambiar el tamaño de la ventana
      if (tamano_cambio)
      {
        escena.nodos.posicionar(texto_fps.valor, 10.0f, pantalla_y - 30.0f, 0.0f);
        escena.nodos.posicionar(texto_hud.valor, 10.0f, pantalla_y - 70.0f, 0.0f);
        tamano_cambio = false;
      }

      auto vp = Mate::x_m_m(camara.obtener_proyeccion(aspecto), camara.obtener_vista());

      // Animaciones
      escena.nodos.rotar(elipse_flat.valor, {1.0f, 1.0f, 0.0f}, dt * 0.5f);
      escena.nodos.rotar(nucleo.valor, {0.0f, 1.0f, 0.0f}, dt * 0.5f);
      escena.nodos.rotar(torso.valor, {0.0f, 1.0f, 0.0f}, dt * 0.5f);

      // Pasada de matrices y dibujo
      escena.actualizar_matrices();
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