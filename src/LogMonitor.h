#ifndef LOG_MONITOR_H
#define LOG_MONITOR_H

#include "Arduino.h"
#include "DadosTelemetria.h"
#include "BufferCircular.h"
#include "CSV.h"
#include "LogRemoto.h"

class LogMonitor
{
public:
  void imprimirCabecalhoCSV()
  {
    CSV::imprimirCabecalho(logRemoto);
  }

  void imprimirLinhaCSV(const DadosTelemetria &dados, const char *estado, const char *fase = "MONITORAMENTO")
  {
    CSV::imprimirLinha(logRemoto, dados, estado, fase);
  }

  void imprimirBuffer(const BufferCircular &buffer)
  {
    logRemoto.println("--- BUFFER DO SINISTRO ---");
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
    logRemoto.println("--- FIM DO BUFFER ---");
  }
};

#endif