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
#include <Renderizador_openGL.h>
#include <cmath>
#include <Audio.h>

static int pantalla_x = 1200;
static int pantalla_y = 600;
float aspecto = static_cast<float>(pantalla_x) / static_cast<float>(pantalla_y);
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
  //#####################################################################################################
  try
  {
    Shader_openGL shader("shaders/principal.glsl");
    Shader_openGL shader_texto("shaders/texto.glsl");
    Gestor gestor;
    Escena escena;
    Renderizador_openGL renderizador;
    Camara camara;

    shader.activar();
    shader.enviar_v3("u_luz_dir", Mate::normalizar({0.5f, 0.8f, 0.6f}));

    Nodo ancla_camara = escena.crear_nodo();

    Malla malla_panel = Forma::crear_rectangulo(300.0f, 50.0f, gestor);

    Datos_material datos_hud;
    datos_hud.definir_sin_luz(true);
    Material material_hud = gestor.crear_material(datos_hud);

    Forma_hud panel = escena.crear_forma_hud(malla_panel, material_hud);
    escena.posicionar(panel, {170.0f, 25.0f + 10.0f, 0.0f});   // esquina inferior izquierda, con margen de 10 px
    escena.tinturar(panel, {0.0f, 0.0f, 0.5f, 1.0f});

    Datos_material datos;
    datos.definir_sin_luz(true);
    Material material_sin_luz = gestor.crear_material(datos);

    Modelo cubo = escena.crear_modelo(Forma::crear_cubo(3.0f, gestor), Nodo{}, material_sin_luz);
    escena.posicionar(cubo, {10.0f, 0.0f, -5.0f});
    escena.tinturar(cubo, {1.0f, 0.0f, 0.0f, 1.0f});

    Textura gato_imagen = gestor.crear_textura("imagenes/gato.jpg");
    Datos_material datos_gato;
    datos_gato.agregar_textura_color(gato_imagen);
    Material gato_material = gestor.crear_material(datos_gato);

    Malla rectangulo = Forma::crear_cubo(1.0f, gestor);
    Modelo gato = escena.crear_modelo(rectangulo, Nodo{}, gato_material);

    escena.posicionar(gato, {0.0f, 0.0f, -18.0f});
    escena.escalar(gato, 2.0f);

    Textura shrek_imagen = gestor.crear_textura("imagenes/shrek.png");
    Datos_material datos_shrek;
    datos_shrek.definir_alfa(Modo_alfa::MASCARA, 0.5f);
    datos_shrek.agregar_textura_color(shrek_imagen);
    Material shrek_material = gestor.crear_material(datos_shrek);

    Malla cuadrado = Forma::crear_cuadrado(5.0f, gestor);
    Modelo shrek = escena.crear_modelo(cuadrado, Nodo{}, shrek_material);

    escena.posicionar(shrek, {0.0f, 0.0f, -15.0f});

    // --- Elipses ---
    Malla id_elipse_smooth = Forma::crear_elipsoide_smooth(3.0f, 1.0f, 1.0f, 32, 16, gestor);
    Malla id_elipse_flat   = Forma::crear_elipsoide_flat(3.0f, 1.0f, 1.0f, 32, 16, gestor);

    Modelo elipse_smooth = escena.crear_modelo(id_elipse_flat);
    escena.posicionar(elipse_smooth, {-5.0f, 0.0f, -5.0f});
    escena.tinturar(elipse_smooth, {1.0f, 0.0f, 0.0f, 1.0f});

    Modelo elipse_flat = escena.crear_modelo(id_elipse_smooth);
    escena.posicionar(elipse_flat, {5.0f, 0.0f, -5.0f});
    escena.tinturar(elipse_flat, {0.0f, 1.0f, 0.0f, 1.0f});

    // --- Elipse con textura de madera ---
    Textura madera = gestor.crear_textura("texturas/madera.png");
    Datos_material datos_madera;
    datos_madera.agregar_textura_color(madera);
    Material material_madera = gestor.crear_material(datos_madera);

    Modelo elipse_textura = escena.crear_modelo(id_elipse_smooth, Nodo{}, material_madera);
    escena.posicionar(elipse_textura, {0.0f, 0.0f, -10.0f});

    // --- Jerarquía: nucleo -> torso -> brazos ---
    Nodo nucleo = escena.crear_nodo();
    Nodo torso  = escena.crear_nodo(nucleo);
    Modelo brazo  = escena.crear_modelo(id_elipse_flat, torso);
    Modelo brazo2 = escena.crear_modelo(id_elipse_flat, torso);

    escena.tinturar(brazo, {0, 0, 1, 1});
    escena.tinturar(brazo2, {0, 0, 1, 1});

    escena.posicionar(torso, {-20, 0, -30});
    escena.posicionar(brazo, {8, 0, 0});
    escena.posicionar(brazo2, {-8, 0, 0});

    // --- Cuervo ---
    Nodo cuervo = Importador::cargar_gltf("modelos/scroll/scene.gltf", gestor, escena);
    escena.escalar(cuervo, 0.02f);
    escena.posicionar(cuervo, {-20, 0, 0});

        // --- BoxAnimated ---
    auto caja = Importador::cargar_gltf_completo("../Models/BoxAnimated/glTF/BoxAnimated.gltf", gestor, escena);
    escena.posicionar(caja.raiz, {4.0f, 2.0f, -3.0f});

    Reproductor reproductor_caja(caja.animaciones[0], caja.nodos);

    // --- Fox animado ---
    Modelo_importado zorro = Importador::cargar_gltf_completo("../Models/Fox/glTF/Fox.gltf", gestor, escena);
    escena.escalar(zorro.raiz, 0.03f);   // el Fox mide ~100 unidades

    escena.posicionar(zorro.raiz, {-10.0f, 0.0f, -3.0f});
    Reproductor reproductor_zorro(zorro.animaciones[1], zorro.nodos);   // 0 = Survey, 1 = Walk, 2 = Run

    // --- Robot ---
    Modelo_importado robot = Importador::cargar_gltf_completo("modelos/robot/scene.gltf", gestor, escena, ancla_camara);
    escena.escalar(robot.raiz, 2.0f); 
    escena.posicionar(robot.raiz, {0.0f, -2.0f, -3.0f});
    escena.orientar(robot.raiz, Mate::q_desde_eje({0.0f, 1.0f, 0.0f}, Mate::PI));
    Reproductor reproductor_robot(robot.animaciones[0], robot.nodos); 
    reproductor_robot.definir_velocidad(2.0f);

    std::cout << "Cantidad de animaciones del robot: " << robot.animaciones.size() << "\n";

    // --- 100 zorros: el original más 99 clones, cada uno con su Reproductor ---
    std::vector<Reproductor> reproductores_zorros;
    const int lado_zorro = 3;

    for (int i = 0; i < lado_zorro; i++)
    {
      for (int j = 0; j < lado_zorro; j++)
      {
        //const bool es_original = (i == 0 && j == 0);
        //Modelo_importado instancia = es_original ? zorro : Importador::clonar_modelo(zorro, escena);

        Modelo_importado instancia = Importador::clonar_modelo(zorro, escena);

        escena.posicionar(instancia.raiz, {60.0f + i * 6.0f, 0.0f, -5.0f - j * 6.0f});

        Reproductor r(instancia.animaciones[(i + j) % 3], instancia.nodos);
        r.definir_tiempo(0.13f * static_cast<float>(i * lado_zorro + j));
        r.definir_velocidad(0.8f + 0.04f * static_cast<float>(j));
        reproductores_zorros.push_back(std::move(r));
      }
    }
    //-------------------------------------------------------------------------------

    // --- InterpolationTest: prueba de interpolaciones ---
    Modelo_importado interp = Importador::cargar_gltf_completo("../Models/InterpolationTest/glTF/InterpolationTest.gltf", gestor, escena);
    escena.posicionar(interp.raiz, {-10.0f, 3.0f, -10.0f});

    std::vector<Reproductor> reproductores_interp;
    for (const Animacion id : interp.animaciones)
      reproductores_interp.emplace_back(id, interp.nodos);
    
    //-------------------------------------------------------------------------------
    // --- 400 esferas ---
    const int lado_esfera = 10;
    Malla malla_prueba = Forma::crear_esfera_smooth(0.5f, 16, 8, gestor);

    for (int i = 0; i < lado_esfera; i++)
    {
      for (int j = 0; j < lado_esfera; j++)
      {
        Modelo m = escena.crear_modelo(malla_prueba);
        escena.posicionar(m, {i * 2.0f, 5.0f, -40.0f - j * 2.0f});
        escena.tinturar(m, {i / (float)lado_esfera, j / (float)lado_esfera, 0.5f, 1.0f});
      }
    }

    // --- Link y sus 100 copias ---
    Nodo link = Importador::cargar_gltf("modelos/link/scene.gltf", gestor, escena);
    escena.escalar(link, {0.2f, 0.2f, 0.2f});

    const int lado_link = 5;
    for (int i = 0; i < lado_link; i++)
    {
      for (int j = 0; j < lado_link; j++)
      {
        Nodo copia = (i == 0 && j == 0) ? link : escena.clonar(link);
        escena.posicionar(copia, {i * 6.0f, 0.0f, -40.0f - j * 6.0f});
      }
    }

    // --- Texto ---
    Datos_fuente fuente("fuentes/unispace.json", "fuentes/unispace.png", gestor);

    // Texto 3D en el mundo
    Malla malla_hola = fuente.crear_malla_texto("Hola mundo Ásdruel Ñoñö", 1.0f, gestor);
    Texto texto = escena.crear_texto(malla_hola, fuente.obtener_material());
    escena.posicionar(texto, {-3.0f, 2.0f, 0.0f});
    escena.tinturar(texto, {1.0f, 1.0f, 0.0f, 1.0f});

    // Texto HUD fijo
    Malla malla_hud = fuente.crear_malla_texto("Hola HUD", 24.0f, gestor);
    Texto_hud texto_hud = escena.crear_texto_hud(malla_hud, fuente.obtener_material());

    // Texto HUD que cambia (FPS)
    Malla malla_fps = fuente.crear_malla_texto_dinamico(32, gestor);
    Texto_hud texto_fps = escena.crear_texto_hud(malla_fps, fuente.obtener_material());
    std::string cadena_ultima_fps;

    Malla malla_cursor = fuente.crear_malla_texto_dinamico(32, gestor);
    Texto_hud texto_cursor = escena.crear_texto_hud(malla_cursor, fuente.obtener_material());
    std::string cadena_ultima_cursor;

    escena.posicionar(texto_cursor, {50.0f, 22.0f, 0.0f});
    //----------------------------------------------------------------------------------------------
    // ----- Audio ------

    Audio audio;
    Sonido sonido_prueba = audio.cargar("audio/house.mp3");

    Voz voz_prueba = audio.crear_voz(sonido_prueba);
    audio.definir_volumen(voz_prueba, 0.5f);
    audio.reproducir(voz_prueba);
    audio.definir_bucle(voz_prueba, true);
    audio.parar(voz_prueba);

    //------------------------------------------------------------------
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

      // Ratón -> coordenadas del HUD (origen abajo a la izquierda, en píxeles del framebuffer)
      double raton_x = 0.0, raton_y = 0.0;
      glfwGetCursorPos(ventana, &raton_x, &raton_y);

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
                   std::to_string(escena.obt_modelos().obt_cantidad()) + " items";
        glfwSetWindowTitle(ventana, newTitle.c_str());

        // Texto HUD de FPS: solo se actualiza si el texto cambió
        char cadena_nueva_fps[32];
        std::snprintf(cadena_nueva_fps, sizeof(cadena_nueva_fps), "%.0f FPS", fps);
        if (cadena_nueva_fps != cadena_ultima_fps)
        {
          fuente.actualizar_malla_texto(malla_fps, cadena_nueva_fps, 24.0f, gestor);
          cadena_ultima_fps = cadena_nueva_fps;
        }

        prevTime = crntTime;
        counter = 0;
      }

      double tiempo_ahora = glfwGetTime();
      float dt = static_cast<float>(tiempo_ahora - tiempo_anterior);
      tiempo_anterior = tiempo_ahora;

      camara.procesar_teclado(ventana, dt);

      std::string cadena_nueva_cursor = "X: " + std::to_string(static_cast<int>(raton_x)) +
                           "  Y: " + std::to_string(static_cast<int>(raton_y));
      if (cadena_nueva_cursor != cadena_ultima_cursor)
      {
        fuente.actualizar_malla_texto(malla_cursor, cadena_nueva_cursor, 24.0f, gestor);
        cadena_ultima_cursor = cadena_nueva_cursor;
      }

      // Anclaje del HUD: se reposiciona solo al cambiar el tamaño de la ventana
      if (tamano_cambio)
      {
        escena.posicionar(texto_fps, {10.0f, pantalla_y - 30.0f, 0.0f});
        escena.posicionar(texto_hud, {10.0f, pantalla_y - 70.0f, 0.0f});
        tamano_cambio = false;
      }

      auto vp = Mate::x_m_m(camara.obtener_proyeccion(aspecto), camara.obtener_vista());

      // Movimientos
      escena.rotar(elipse_flat, {1.0f, 1.0f, 0.0f}, dt * 0.5f);
      escena.rotar(nucleo, {0.0f, 1.0f, 0.0f}, dt * 0.5f);
      escena.rotar(torso, {0.0f, 1.0f, 0.0f}, dt * 0.5f);

      escena.rotar(gato, {0.0f, 1.0f, 0.0f}, dt * 0.5f);

      if (glfwGetKey(ventana, GLFW_KEY_Z) == GLFW_PRESS)
      {
        escena.rotar(robot.raiz, {0.0f, 1.0f, 0.0f}, dt * 1.0f);
      }
      if (glfwGetKey(ventana, GLFW_KEY_X) == GLFW_PRESS)
      {
        escena.rotar(robot.raiz, {0.0f, 1.0f, 0.0f}, dt * - 1.0f);
      }

      escena.posicionar(ancla_camara, camara.obtener_pos());
      escena.orientar(ancla_camara, Mate::q_desde_eje({0.0f, 1.0f, 0.0f}, camara.obtener_giro().y));

      // Animaciones
      reproductor_caja.actualizar(dt, escena, gestor);
      reproductor_zorro.actualizar(dt, escena, gestor);
      reproductor_robot.actualizar(dt, escena, gestor);
      for (Reproductor& r : reproductores_zorros) r.actualizar(dt, escena, gestor);
      for (Reproductor& r : reproductores_interp) r.actualizar(dt, escena, gestor);

      // Pasada de matrices y dibujo
      escena.actualizar_matrices();
      escena.actualizar_paletas(gestor);
      renderizador.dibujar(escena, gestor, shader, shader_texto, vp, static_cast<float>(pantalla_x), static_cast<float>(pantalla_y));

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