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

  void imprimirLinhaCSV(const DadosTelemetria &dados, const char *estado, const char *fase = "MONITORAMENTO")
  {
    CSV::imprimirLinha(Serial, dados, estado, fase);
  }

  void imprimirBuffer(const BufferCircular &buffer)
  {
    Serial.println("--- BUFFER DO SINISTRO ---");
    for (int i = 0; i < buffer.getTamanho(); ++i)
    {
      DadosTelemetria dados;
      EstadoMoto estado;
      if (buffer.obterAmostra(i, dados, estado))
      {
        const char *fase = i == buffer.getTamanho() - 1 ? "CONFIRMACAO" : "PRE_EVENTO";
        imprimirLinhaCSV(dados, textoEstado(estado), fase);
      }
    }
    Serial.println("--- FIM DO BUFFER ---");
  }
};

#endif