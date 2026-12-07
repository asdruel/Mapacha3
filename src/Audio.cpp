#include <Audio.h>

#include <Archivo.h>

#include <algorithm>
#include <stdexcept>

namespace
{
  constexpr ma_uint32 CANALES = 2;
  constexpr ma_uint32 FRECUENCIA = 48000;
}

// ---------------------------------------------------------------
// Hilo de audio: mezcla todas las voces activas
// ---------------------------------------------------------------
void Motor_audio::al_pedir_audio(ma_device* dispositivo, void* salida, const void*, ma_uint32 cuadros)
{
  Motor_audio* yo = static_cast<Motor_audio*>(dispositivo->pUserData);
  float* out = static_cast<float*>(salida);

  std::fill(out, out + static_cast<std::size_t>(cuadros) * CANALES, 0.0f);

  std::lock_guard<std::mutex> candado(yo->m_mutex);

  for (Datos_voz& v : yo->m_voces)
  {
    if (!v.usada || !v.sonando) continue;

    const Datos_sonido& s = yo->m_sonidos[v.sonido.valor];

    for (ma_uint32 i = 0; i < cuadros; i++)
    {
      if (v.cuadro >= s.cuadros)
      {
        if (v.bucle && s.cuadros > 0) v.cuadro = 0;
        else { v.sonando = false; v.cuadro = 0; break; }
      }

      out[i * 2]     += s.muestras[v.cuadro * 2]     * v.volumen;
      out[i * 2 + 1] += s.muestras[v.cuadro * 2 + 1] * v.volumen;
      v.cuadro++;
    }
  }

  // Varias voces suman y pueden pasar de 1.0: se recorta para no desbordar
  for (std::size_t i = 0; i < static_cast<std::size_t>(cuadros) * CANALES; i++)
    out[i] = std::clamp(out[i], -1.0f, 1.0f);
}

// ---------------------------------------------------------------
// Constructor / destructor
// ---------------------------------------------------------------
Motor_audio::Motor_audio()
{
  ma_device_config config = ma_device_config_init(ma_device_type_playback);
  config.playback.format   = ma_format_f32;
  config.playback.channels = CANALES;
  config.sampleRate        = FRECUENCIA;
  config.dataCallback      = al_pedir_audio;
  config.pUserData         = this;

  if (ma_device_init(nullptr, &config, &m_dispositivo) != MA_SUCCESS)
    throw std::runtime_error("Audio: no se pudo abrir el dispositivo de salida");
  m_dispositivo_listo = true;

  if (ma_device_start(&m_dispositivo) != MA_SUCCESS)
  {
    ma_device_uninit(&m_dispositivo);
    m_dispositivo_listo = false;
    throw std::runtime_error("Audio: no se pudo iniciar el dispositivo de salida");
  }
}

Motor_audio::~Motor_audio()
{
  // Detiene el hilo de audio antes de que se destruyan las tablas
  if (m_dispositivo_listo) ma_device_uninit(&m_dispositivo);
}

// ---------------------------------------------------------------
// Sonidos
// ---------------------------------------------------------------
Sonido Motor_audio::cargar(const std::string& ruta)
{
  const std::vector<unsigned char> bytes = Archivo::leer_binario(ruta);

  // El decodificador convierte todo al formato del dispositivo
  ma_decoder_config config = ma_decoder_config_init(ma_format_f32, CANALES, FRECUENCIA);
  ma_decoder decodificador;
  if (ma_decoder_init_memory(bytes.data(), bytes.size(), &config, &decodificador) != MA_SUCCESS)
    throw std::runtime_error("Audio: no se pudo decodificar '" + ruta + "'");

  // Se decodifica fuera del candado: es lo lento y no toca datos compartidos
  Datos_sonido datos;
  constexpr ma_uint32 BLOQUE = 4096;
  std::vector<float> bloque(static_cast<std::size_t>(BLOQUE) * CANALES);

  for (;;)
  {
    ma_uint64 leidos = 0;
    ma_decoder_read_pcm_frames(&decodificador, bloque.data(), BLOQUE, &leidos);
    if (leidos == 0) break;

    datos.muestras.insert(datos.muestras.end(), bloque.begin(), bloque.begin() + leidos * CANALES);
    datos.cuadros += leidos;
  }
  ma_decoder_uninit(&decodificador);

  if (datos.cuadros == 0)
    throw std::runtime_error("Audio: '" + ruta + "' no contiene audio");

  std::lock_guard<std::mutex> candado(m_mutex);
  m_sonidos.push_back(std::move(datos));
  return Sonido{ static_cast<std::uint32_t>(m_sonidos.size() - 1) };
}

// ---------------------------------------------------------------
// Voces
// ---------------------------------------------------------------
Voz Motor_audio::crear_voz(Sonido sonido)
{
  std::lock_guard<std::mutex> candado(m_mutex);

  if (!sonido.valido() || sonido.valor >= m_sonidos.size())
    throw std::runtime_error("Audio: Id_sonido invalido");

  for (std::size_t i = 0; i < m_voces.size(); i++)
  {
    if (m_voces[i].usada) continue;

    m_voces[i] = Datos_voz{};
    m_voces[i].usada  = true;
    m_voces[i].sonido = sonido;
    return Voz{ static_cast<std::uint32_t>(i) };
  }

  return Voz{};   // no hay sitio
}

Motor_audio::Datos_voz* Motor_audio::buscar_voz(Voz voz)
{
  if (!voz.valido() || voz.valor >= m_voces.size()) return nullptr;
  Datos_voz& v = m_voces[voz.valor];
  return v.usada ? &v : nullptr;
}

const Motor_audio::Datos_voz* Motor_audio::buscar_voz(Voz voz) const
{
  if (!voz.valido() || voz.valor >= m_voces.size()) return nullptr;
  const Datos_voz& v = m_voces[voz.valor];
  return v.usada ? &v : nullptr;
}

void Motor_audio::liberar(Voz voz)
{
  std::lock_guard<std::mutex> candado(m_mutex);
  if (Datos_voz* v = buscar_voz(voz)) *v = Datos_voz{};
}

void Motor_audio::reproducir(Voz voz)
{
  std::lock_guard<std::mutex> candado(m_mutex);
  if (Datos_voz* v = buscar_voz(voz)) v->sonando = true;
}

void Motor_audio::parar(Voz voz)
{
  std::lock_guard<std::mutex> candado(m_mutex);
  if (Datos_voz* v = buscar_voz(voz))
  {
    v->sonando  = false;
    v->cuadro = 0;
  }
}

void Motor_audio::definir_volumen(Voz voz, float volumen)
{
  std::lock_guard<std::mutex> candado(m_mutex);
  if (Datos_voz* v = buscar_voz(voz)) v->volumen = std::max(volumen, 0.0f);
}

void Motor_audio::definir_bucle(Voz voz, bool valor)
{
  std::lock_guard<std::mutex> candado(m_mutex);
  if (Datos_voz* v = buscar_voz(voz)) v->bucle = valor;
}

bool Motor_audio::esta_sonando(Voz voz) const
{
  std::lock_guard<std::mutex> candado(m_mutex);
  const Datos_voz* v = buscar_voz(voz);
  return v && v->sonando;
}