#ifndef DADOS_TELEMETRIA_H
#define DADOS_TELEMETRIA_H

#include <stdint.h>

enum EstadoMoto
{
  NORMAL,
  ALERTA_QUEDA,
  ACIDENTE_CONFIRMADO,
  GRAVANDO_SINISTRO,
  SINISTRO_GRAVADO
};

inline const char *textoEstado(EstadoMoto e)
{
  switch (e)
  {
  case NORMAL:
    return "NORMAL";
  case ALERTA_QUEDA:
    return "ALERTA_QUEDA";
  case ACIDENTE_CONFIRMADO:
    return "ACIDENTE_CONFIRMADO";
  case GRAVANDO_SINISTRO:
    return "GRAVANDO_SINISTRO";
  case SINISTRO_GRAVADO:
    return "SINISTRO_GRAVADO";
  default:
    return "DESCONHECIDO";
  }
}

struct DadosTelemetria
{
  char dataHora[20];
  uint32_t milissegundos;
  float ax, ay, az;
  float gx, gy, gz;
  float gTotal;
  float giroTotal;
  float anguloLateral;
  float anguloFrontal;
  float movimentoFrontal;
  const char *lateralTexto;
  const char *frontalTexto;

  // Campos do GPS
  float latitude;
  float longitude;
  float velocidadeKmh;
  bool gpsValido;
};

#endif