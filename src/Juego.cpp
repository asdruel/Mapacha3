#include <Juego.h>

#include <GLFW/glfw3.h>

#include <cstdio>
#include <iostream>
#include <utility>

#include <Datos_material.h>
#include <Forma.h>
#include <Matematica.h>
#include <cmath>

Juego::Juego(Gestor& gestor, Escena& escena, Camara& camara, Audio& audio, GLFWwindow* ventana)
  : m_gestor(gestor), m_escena(escena), m_camara(camara), m_audio(audio), m_ventana(ventana)
{
}

//####################################################################################################################

void Juego::iniciar()
{
  Gestor& gestor = m_gestor;
  Escena& escena = m_escena;

  m_fuente = gestor.crear_fuente("fuentes/unispace.json", "fuentes/unispace.png");

  m_ancla_camara = escena.crear_nodo();

  m_ancla_camara_pos = escena.crear_nodo();

  // --- Panel del HUD ---
  Malla malla_panel = Forma::crear_rectangulo(400.0f, 50.0f, gestor);

  Datos_material datos_hud;
  datos_hud.def_sin_luz(true);
  Material material_hud = gestor.crear_material(datos_hud);

  Forma_hud panel = escena.crear_forma_hud(malla_panel, material_hud);
  escena.posicionar(panel, {225.0f, 25.0f + 10.0f, 0.0f});   // esquina inferior izquierda, con margen de 10 px
  escena.tinturar(panel, {0.0f, 0.0f, 0.5f, 1.0f});

  // --- Cuadrícula ---
  const int   celdas = 1000;      // celdas por lado
  const float tam    = 1.0f;    // lado de cada celda
  const float mitad  = celdas * tam * 0.5f;

  std::vector<float> vertices_grid;
  std::vector<unsigned int> indices_grid;

  for (int i = 0; i <= celdas; i++)
  {
    const float p = -mitad + i * tam;

    // Línea paralela al eje X (a la profundidad z = p)
    unsigned int base = static_cast<unsigned int>(vertices_grid.size() / 3);
    vertices_grid.insert(vertices_grid.end(), { -mitad, 0.0f, p,    mitad, 0.0f, p });
    indices_grid.insert(indices_grid.end(), { base, base + 1 });

    // Línea paralela al eje Z (en x = p)
    base = static_cast<unsigned int>(vertices_grid.size() / 3);
    vertices_grid.insert(vertices_grid.end(), { p, 0.0f, -mitad,    p, 0.0f, mitad });
    indices_grid.insert(indices_grid.end(), { base, base + 1 });
  }

  Formulario_malla formulario_grid;
  formulario_grid.topologia = Formulario_malla::Topologia::LINEAS;
  formulario_grid.atributos = { 3 };

  Malla malla_grid = gestor.crear_malla(vertices_grid, indices_grid, formulario_grid);

  Datos_material datos_grid;
  datos_grid.def_sin_luz(true);
  datos_grid.def_alfa(Modo_alfa::MEZCLA); 
  datos_grid.def_orden(-1);
  Material material_grid = gestor.crear_material(datos_grid);

  Modelo grid = escena.crear_modelo(malla_grid, Nodo{}, material_grid);
  escena.tinturar(grid, {1.0f, 1.0f, 1.0f, 0.1f});   // gris

  m_nodo_grid = escena.obt_nodo(grid);

  // --- Cubo rojo sin luz ---
  Datos_material datos;
  datos.def_sin_luz(true);
  Material material_sin_luz = gestor.crear_material(datos);

  sol = escena.crear_modelo(Forma::crear_esfera_flat(10.0f, 16, 8, gestor), m_ancla_camara_pos, material_sin_luz);
  escena.posicionar(sol, {60.0f, 60.0f, 60.0f});
  escena.tinturar(sol, {1.0f, 1.0f, 1.0f, 1.0f});

  // --- Gato ---
  Textura gato_imagen = gestor.crear_textura("imagenes/gato.jpg");
  Datos_material datos_gato;
  datos_gato.agregar_textura_color(gato_imagen);
  Material gato_material = gestor.crear_material(datos_gato);

  Malla rectangulo = Forma::crear_cubo(1.0f, gestor);
  Modelo gato = escena.crear_modelo(rectangulo, Nodo{}, gato_material);
  escena.posicionar(gato, {0.0f, 0.0f, -18.0f});
  escena.escalar(gato, 2.0f);

  // --- Shrek ---
  Textura shrek_imagen = gestor.crear_textura("imagenes/shrek.png");
  Datos_material datos_shrek;
  datos_shrek.def_alfa(Modo_alfa::MASCARA, 0.5f);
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

  m_elipse_flat = escena.crear_modelo(id_elipse_smooth);
  escena.posicionar(m_elipse_flat, {5.0f, 0.0f, -5.0f});
  escena.tinturar(m_elipse_flat, {0.0f, 1.0f, 0.0f, 1.0f});

  // --- Elipse con textura de madera ---
  Textura madera = gestor.crear_textura("texturas/madera.png");
  Datos_material datos_madera;
  datos_madera.agregar_textura_color(madera);
  Material material_madera = gestor.crear_material(datos_madera);

  Modelo elipse_textura = escena.crear_modelo(id_elipse_smooth, Nodo{}, material_madera);
  escena.posicionar(elipse_textura, {0.0f, 0.0f, -10.0f});

  // --- Jerarquía: nucleo -> torso -> brazos ---
  m_nucleo = escena.crear_nodo();
  m_torso  = escena.crear_nodo(m_nucleo);
  brazo  = escena.crear_modelo(id_elipse_flat, m_torso);
  Modelo brazo2 = escena.crear_modelo(id_elipse_flat, m_torso);

  escena.tinturar(brazo, {0, 0, 1, 1});
  escena.tinturar(brazo2, {0, 0, 1, 1});

  escena.posicionar(m_torso, {-20, 0, -30});
  escena.posicionar(brazo, {8, 0, 0});
  escena.posicionar(brazo2, {-8, 0, 0});

  // --- Cuervo ---
  Nodo cuervo = Importador::cargar_gltf("modelos/tablero_pirata/scene.gltf", gestor, escena);
  escena.escalar(cuervo, 0.02f);
  escena.posicionar(cuervo, {0, -5, 100});

  // --- BoxAnimated ---
  Modelo_importado caja = Importador::cargar_gltf_completo("../Models/BoxAnimated/glTF/BoxAnimated.gltf", gestor, escena);
  escena.posicionar(caja.raiz, {4.0f, 2.0f, -3.0f});
  m_reproductores.emplace_back(caja.animaciones[0], caja.nodos);

  // --- Fox animado ---
  Modelo_importado zorro = Importador::cargar_gltf_completo("../Models/Fox/glTF/Fox.gltf", gestor, escena);
  escena.escalar(zorro.raiz, 0.03f);   // el Fox mide ~100 unidades
  escena.posicionar(zorro.raiz, {-10.0f, 0.0f, -3.0f});
  m_reproductores.emplace_back(zorro.animaciones[1], zorro.nodos);   // 0 = Survey, 1 = Walk, 2 = Run

  // --- Robot ---
  Modelo_importado robot = Importador::cargar_gltf_completo("modelos/robot/scene.gltf", gestor, escena, m_ancla_camara);
  m_robot_raiz = robot.raiz;
  escena.escalar(robot.raiz, 2.0f);
  escena.posicionar(robot.raiz, {0.0f, -2.0f, -3.0f});
  escena.orientar(robot.raiz, Mate::q_desde_eje({0.0f, 1.0f, 0.0f}, Mate::PI));

  Reproductor reproductor_robot(robot.animaciones[0], robot.nodos);
  reproductor_robot.def_velocidad(2.0f);
  m_reproductores.push_back(std::move(reproductor_robot));

  std::cout << "Cantidad de animaciones del robot: " << robot.animaciones.size() << "\n";

  // --- Zorros clonados, cada uno con su Reproductor ---
  const int lado_zorro = 3;
  for (int i = 0; i < lado_zorro; i++)
  {
    for (int j = 0; j < lado_zorro; j++)
    {
      Modelo_importado instancia = Importador::clonar_modelo(zorro, escena);
      escena.posicionar(instancia.raiz, {60.0f + i * 6.0f, 0.0f, -5.0f - j * 6.0f});

      Reproductor r(instancia.animaciones[(i + j) % 3], instancia.nodos);
      r.def_tiempo(0.13f * static_cast<float>(i * lado_zorro + j));
      r.def_velocidad(0.8f + 0.04f * static_cast<float>(j));
      m_reproductores.push_back(std::move(r));
    }
  }

  // --- InterpolationTest: prueba de interpolaciones ---
  Modelo_importado interp = Importador::cargar_gltf_completo("../Models/InterpolationTest/glTF/InterpolationTest.gltf", gestor, escena);
  escena.posicionar(interp.raiz, {-10.0f, 3.0f, -10.0f});
  for (const Animacion id : interp.animaciones)
    m_reproductores.emplace_back(id, interp.nodos);

  // --- Esferas ---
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

  // --- Link y sus copias ---
  link = Importador::cargar_gltf("modelos/link/scene.gltf", gestor, escena);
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
  const Datos_fuente& fuente = gestor.obt_fuente(m_fuente);

  // Texto 3D en el mundo
  Malla malla_hola = fuente.crear_malla_texto("Hola mundo Ásdruel Ñoñö", 1.0f, gestor);
  Texto texto = escena.crear_texto(malla_hola, m_fuente);
  escena.posicionar(texto, {-3.0f, 2.0f, 0.0f});
  escena.tinturar(texto, {1.0f, 1.0f, 0.0f, 1.0f});

  // Texto HUD fijo
  Malla malla_hud = fuente.crear_malla_texto("Hola HUD", 24.0f, gestor);
  m_texto_hud = escena.crear_texto_hud(malla_hud, m_fuente);

  // Texto HUD que cambia (FPS)
  m_malla_fps = fuente.crear_malla_texto_dinamico(32, gestor);
  m_texto_fps = escena.crear_texto_hud(m_malla_fps, m_fuente);

  // Texto HUD del cursor
  m_malla_cursor = fuente.crear_malla_texto_dinamico(32, gestor);
  m_texto_cursor = escena.crear_texto_hud(m_malla_cursor, m_fuente);
  escena.posicionar(m_texto_cursor, {45.0f, 38.0f, 0.0f});
  escena.escalar(m_texto_cursor, 0.7f);

  // --- Audio ---
  Sonido sonido_prueba = m_audio.cargar("audio/pokke.mp3");
  m_voz_prueba = m_audio.crear_voz(sonido_prueba);
  m_audio.def_volumen(m_voz_prueba, 0.5f);
  m_audio.reproducir(m_voz_prueba);
  m_audio.def_bucle(m_voz_prueba, true);
  m_audio.parar(m_voz_prueba);

  //LINEAS

  // y = 0.01 para que no se mezclen con la cuadrícula
  m_boceto.agregar_linea({0, 0, 0}, {5, 0, 0});
  m_boceto.agregar_linea({0, 0, 2}, {5, 0, 7});
  m_boceto.agregar_linea({-2, 0, 2}, {-7, 0, 7});
  m_boceto.agregar_linea({8, 0, 0}, {8, 0, 5});
  m_boceto.agregar_linea({7, 0, 0}, {7, 5,  0});

  const Geometria g = m_boceto.generar();
  malla = gestor.crear_malla(g.vertices, g.indices, g.formulario);

  Datos_material datos_boceto;
  datos_boceto.def_sin_luz(true);
  Modelo dibujo = escena.crear_modelo(malla, Nodo{}, gestor.crear_material(datos_boceto));
  escena.tinturar(dibujo, {1.0f, 0.0f, 0.0f, 1.0f});

  m_boceto.numero = dibujo;

  // primer click
  int fw = 0, fh = 0;
  glfwGetFramebufferSize(m_ventana, &fw, &fh);
  m_selector.seleccionar(m_escena, m_gestor, Mate::matriz_identidad,
                        0, 0, fw, fh, m_nodo_grid);
}

//####################################################################################################################

void Juego::actualizar(float dt, int alto, bool tamano_cambio)
{
  m_camara.procesar_teclado(m_ventana, dt);

  // Ratón -> texto del HUD
  double raton_x = 0.0, raton_y = 0.0;
  glfwGetCursorPos(m_ventana, &raton_x, &raton_y);

  int w = 0, h = 0;
  glfwGetWindowSize(m_ventana, &w, &h);

  const float nx = static_cast<float>(2.0 * raton_x / w - 1.0);
  const float ny = static_cast<float>(1.0 - 2.0 * raton_y / h);
  const float k = std::tan(m_camara.obt_angulo_vision() / 2.0f);   // tan(fov/2)

  const Mate::Trio g = m_camara.obt_giro();
  const auto rot = Mate::x_m_m(Mate::obt_m_rotacionY(g.y), Mate::obt_m_rotacionX(g.x));
  const auto d   = Mate::x_m_v(rot, { nx * k * w / h, ny * k, -1.0f, 0.0f });   // dirección del rayo
  const Mate::Trio o = m_camara.obt_pos();

  //----------------------------------------------------

  const bool clic = glfwGetMouseButton(m_ventana, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
  if (clic && !m_clic_antes)
  {
    int fw = 0, fh = 0;
    glfwGetFramebufferSize(m_ventana, &fw, &fh);

    if (fw > 0 && fh > 0 && w > 0 && h > 0)
    {
      const auto vp = Mate::x_m_m(m_camara.obt_proyeccion(static_cast<float>(fw) / fh),
                                  m_camara.obt_vista());
                                  
      const auto r = m_selector.seleccionar(m_escena, m_gestor, vp,
                        static_cast<int>(raton_x * fw / w), static_cast<int>(raton_y * fh / h),
                        fw, fh, m_nodo_grid);

      const Nodo n = Nodo{r[0]};
      
      if (n.valido()) std::cout << "Seleccionado el nodo " << n.valor 
                                << " - " << m_escena.obt_nodo(m_boceto.numero).valor <<" - "
                                << m_boceto.obt_nombre(m_boceto.localizar(r[1]))
                                << " - "
                                << m_boceto.localizar(r[1]).indice
                                << '\n' ;
      m_seleccionado = n;
      triangulos = r[1];
    }
  }
  m_clic_antes = clic;

  if (glfwGetKey(m_ventana, GLFW_KEY_DELETE) == GLFW_PRESS && m_seleccionado.valido())
  {
    //m_escena.desconectar(m_seleccionado);
    m_boceto.desconectar(m_boceto.localizar(triangulos));

    const Geometria g2 = m_boceto.generar();
    m_gestor.actualizar_malla(malla,g2.vertices, g2.indices);

    m_seleccionado = Nodo{};   // ya no hay nada seleccionado
  }
  //----------------------------------------------------

  // Dónde toca el suelo
  double raton_x_3d = 0.0, raton_y_3d = 0.0, raton_z_3d = 0.0;
  bool hay_punto = false;
  if (std::fabs(d[1]) > 1e-6f)
  {
    const float t = -o.y / d[1];
    if (t > 0.0f)
    {
      raton_x_3d = o.x + d[0] * t;
      raton_z_3d = o.z + d[2] * t;
      hay_punto = true;
    }
  }

  char b3d[96];
  if (hay_punto)
  {
    std::snprintf(b3d, sizeof(b3d), "X: %.2f - Y: %.2f - Z: %.2f", raton_x_3d, raton_y_3d, raton_z_3d);
  }
  else
  {
    std::snprintf(b3d, sizeof(b3d), "No toca el suelo");
  }

  const std::string cadena_nueva_cursor = "X: " + std::to_string(static_cast<int>(raton_x)) +
                                          " - Y: " + std::to_string(static_cast<int>(raton_y)) +
                                          "\n" + b3d;
                                          
  if (cadena_nueva_cursor != m_cadena_ultima_cursor)
  {
    m_gestor.obt_fuente(m_fuente).actualizar_malla_texto(m_malla_cursor, cadena_nueva_cursor, 24.0f, m_gestor);
    m_cadena_ultima_cursor = cadena_nueva_cursor;
  }

  // Anclaje del HUD: solo se reposiciona al cambiar el tamaño de la ventana
  if (tamano_cambio)
  {
    m_escena.posicionar(m_texto_fps, {10.0f, alto - 30.0f, 0.0f});
    m_escena.posicionar(m_texto_hud, {10.0f, alto - 70.0f, 0.0f});
  }

  // Movimientos
  m_escena.rotar(m_elipse_flat, {1.0f, 1.0f, 0.0f}, dt * 0.5f);
  m_escena.rotar(m_nucleo, {0.0f, 1.0f, 0.0f}, dt * 0.5f);
  m_escena.rotar(m_torso, {0.0f, 1.0f, 0.0f}, dt * 0.5f);

  if (glfwGetKey(m_ventana, GLFW_KEY_Z) == GLFW_PRESS)
    m_escena.rotar(m_robot_raiz, {0.0f, 1.0f, 0.0f}, dt * 1.0f);
  if (glfwGetKey(m_ventana, GLFW_KEY_X) == GLFW_PRESS)
    m_escena.rotar(m_robot_raiz, {0.0f, 1.0f, 0.0f}, dt * -1.0f);

  m_escena.posicionar(m_ancla_camara_pos, m_camara.obt_pos());
  m_escena.posicionar(m_ancla_camara, m_camara.obt_pos());
  m_escena.orientar(m_ancla_camara, Mate::q_desde_eje({0.0f, 1.0f, 0.0f}, m_camara.obt_giro().y));

  // Animaciones
  for (Reproductor& r : m_reproductores)
    r.actualizar(dt, m_escena, m_gestor);

  if (glfwGetKey(m_ventana, GLFW_KEY_N) == GLFW_PRESS)
  {
    m_escena.desconectar(m_escena.obt_raiz(m_nucleo));
    //m_escena.desconectar(m_escena.obt_raiz(m_escena.obt_nodo(brazo)));
    //m_escena.desconectar(link);
  }

}

//####################################################################################################################

void Juego::mostrar_fps(double fps)
{
  char cadena_nueva[32];
  std::snprintf(cadena_nueva, sizeof(cadena_nueva), "%.0f FPS", fps);

  if (m_cadena_ultima_fps != cadena_nueva)
  {
    m_gestor.obt_fuente(m_fuente).actualizar_malla_texto(m_malla_fps, cadena_nueva, 24.0f, m_gestor);
    m_cadena_ultima_fps = cadena_nueva;
  }
}