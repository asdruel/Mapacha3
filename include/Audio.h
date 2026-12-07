#pragma once

#include <lib/miniaudio.h>
#include <Id.h>

#include <array>
#include <cstddef>
#include <mutex>
#include <string>
#include <vector>

// =====================================================================
// Motor_audio
//
// Dueño del dispositivo de salida, de los sonidos cargados y de las voces.
// Sigue el diseño del resto del motor: Sonido y Voz son solo ids (números);
// los datos viven en tablas dentro de esta clase y todas las acciones se
// hacen aquí, igual que escena.posicionar(modelo, ...).
//
//   Sonido  = datos decodificados de un archivo, compartidos (como Animacion).
//   Voz     = una reproducción concreta de un Sonido (como un Reproductor).
//
// Uso típico:
//   Motor_audio audio;
//   Sonido s = audio.cargar("sonidos/paso.wav");
//   Voz v = audio.crear_voz(s);
//   audio.definir_volumen(v, 0.5f);
//   audio.reproducir(v);
//
// HILOS
//   El dispositivo llama a al_pedir_audio desde un hilo propio. Todo el
//   estado compartido (m_sonidos, m_voces) se protege con m_mutex. En ese
//   callback NO se reserva memoria ni se llama a nada del resto del motor.
//
// PENDIENTES (por dónde seguir)
//   1. Audio 3D: campos en Datos_voz (es_3d, posicion en el mundo, distancia
//      minima y maxima), definir_posicion / definir_distancias /
//      definir_oyente (posicion y giro de la camara), y en el callback calcular
//      ganancia por distancia y paneo. Interpolar la ganancia dentro del
//      bloque para evitar chasquidos.
//   2. Streaming de musica larga: hoy cargar() decodifica todo a memoria
//      (f32 estereo 48 kHz, ~384 KB por segundo: 3 minutos = ~69 MB).
//      Añadir un modo de lectura por trozos sin cambiar la API de las voces.
//   3. Liberacion automatica de voces que terminan (hoy hay que llamar a
//      liberar). Si se reciclan filas, considerar un contador de generacion
//      en el id para invalidar Voz viejas.
//   4. Grupos de volumen (musica, efectos) y efectos (reverberacion, filtros).
//   5. Si el mutex da problemas (chasquidos con muchas voces), cambiarlo por
//      una cola sin bloqueos. Solo afecta al interior; la API se mantiene.
//   6. cargar(): reservar el vector con ma_decoder_get_length_in_pcm_frames
//      para evitar reasignaciones al decodificar archivos grandes.
//   7. Soporte OGG: en cargar(), detectar "OggS" y decodificar con
//      stb_vorbis_decode_memory (declarado extern "C"), idealmente junto
//      con el streaming. Hoy miniaudio 0.11 no lo lee solo.
// =====================================================================
class Motor_audio
{
  public:
    // Maximo de voces simultaneas. La tabla es fija para que el hilo de audio
    // no tenga que reservar memoria.
    static constexpr std::size_t MAX_VOCES = 32;

    // Abre e inicia el dispositivo de salida.
    // Lanza std::runtime_error si falla.
    Motor_audio();
    ~Motor_audio();

    // Prohibido copiar y mover: el dispositivo guarda un puntero a este objeto.
    Motor_audio(const Motor_audio&) = delete;
    Motor_audio& operator=(const Motor_audio&) = delete;
    Motor_audio(Motor_audio&&) = delete;
    Motor_audio& operator=(Motor_audio&&) = delete;

    // ------------------------------------------------------------------
    // Sonidos
    // ------------------------------------------------------------------

    // Lee el archivo (via Archivo) y lo decodifica completo a memoria en el
    // formato del dispositivo (f32, estereo, 48 kHz). Bloquea hasta terminar:
    // cargar los sonidos largos antes del bucle principal.
    // Siempre crea un Sonido nuevo; reutilizarlo es pasar el id.
    // Lanza std::runtime_error si no se puede leer, decodificar o esta vacio.
    Sonido cargar(const std::string& ruta);

    // ------------------------------------------------------------------
    // Voces
    // ------------------------------------------------------------------

    // Crea una reproduccion sobre un Sonido. Nace detenida, al inicio,
    // con volumen 1 y sin bucle.
    // Devuelve Voz{} (invalida) si ya hay MAX_VOCES en uso.
    // Lanza std::runtime_error si el Sonido no es valido.
    Voz crear_voz(Sonido sonido);

    // Libera la voz para que otra use su sitio. Las voces no se reciclan solas.
    // Una voz invalida o ya liberada se ignora.
    void liberar(Voz voz);

    // A partir de aqui, una Voz invalida o liberada se ignora sin error.

    // Empieza o reanuda. Si la voz ya habia terminado, empieza de nuevo.
    void reproducir(Voz voz);

    // Detiene y vuelve al inicio.
    void parar(Voz voz);

    // 0 = silencio, 1 = volumen original. Los valores negativos se llevan a 0.
    void definir_volumen(Voz voz, float volumen);

    // Si es true, al llegar al final vuelve a empezar sin parar.
    void definir_bucle(Voz voz, bool valor);

    // true si la voz esta en uso y reproduciendose (una voz sin bucle
    // pasa a false sola al terminar).
    bool esta_sonando(Voz voz) const;

  private:
    // Datos de un archivo ya decodificado. Compartidos por todas las voces
    // que lo usan.
    struct Datos_sonido
    {
      std::vector<float> muestras;   // intercaladas: izq, der, izq, der...
      ma_uint64 cuadros = 0;         // un cuadro = una muestra por canal
    };

    // Estado de una reproduccion concreta.
    struct Datos_voz
    {
      bool      usada   = false;     // la fila esta ocupada
      bool      sonando = false;
      bool      bucle   = false;
      float     volumen = 1.0f;
      Sonido    sonido;              // de que Sonido lee
      ma_uint64 cuadro  = 0;         // cuadro de reproduccion actual
    };

    // Corre en el HILO DE AUDIO: no reservar memoria aqui.
    static void al_pedir_audio(ma_device* dispositivo, void* salida, const void* entrada, ma_uint32 cuadros);

    // Requieren m_mutex tomado. Devuelven nullptr si la voz no es valida
    // o no esta en uso.
    Datos_voz*       buscar_voz(Voz voz);
    const Datos_voz* buscar_voz(Voz voz) const;

    ma_device m_dispositivo = {};
    bool      m_dispositivo_listo = false;

    // Protege m_sonidos y m_voces: los usan el juego y el hilo de audio.
    mutable std::mutex m_mutex;
    std::vector<Datos_sonido> m_sonidos;
    std::array<Datos_voz, MAX_VOCES> m_voces;
};