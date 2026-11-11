#ifndef LOG_MONITOR_H
#define LOG_MONITOR_H

#include "Arduino.h"
#include "DadosTelemetria.h"
#include "BufferCircular.h"
#include "CSV.h"

class LogMonitor
{
public:
  void imprimirCabecalhoCSV()
  {
    CSV::imprimirCabecalho(Serial);
  }

  void imprimirLinhaCSV(const DadosTelemetria &dados, const char *estado)
  {
    CSV::imprimirLinha(Serial, dados, estado);
  }

  void imprimirBuffer(const BufferCircular &buffer)
  {
    Serial.println("--- BUFFER DO SINISTRO ---");
    for (int i = 0; i < buffer.getTamanho(); ++i)
    {
      DadosTelemetria dados;
      if (buffer.obterAmostra(i, dados))
        imprimirLinhaCSV(dados, textoEstado(ACIDENTE_CONFIRMADO));
    }
    Serial.println("--- FIM DO BUFFER ---");
  }
};

#endif