#ifndef ARMAZENAMENTO_SD_H
#define ARMAZENAMENTO_SD_H

#include <Arduino.h>
#include <SD.h>
#include "CSV.h"
#include "Configuracao.h"

class ArmazenamentoSD
{
private:
  File arquivo;
  bool pronto = false;
  uint32_t ultimoFlush = 0;

  static const char *nomeArquivo()
  {
    return "/CAIXA.CSV";
  }

public:
  bool iniciar(uint8_t pinoCS)
  {
    if (!SD.begin(pinoCS))
      return false;

    File existente = SD.open(nomeArquivo(), FILE_WRITE);
    if (!existente)
      return false;

    const bool vazio = existente.size() == 0;
    if (vazio)
    {
      CSV::imprimirCabecalho(existente);
      existente.flush();
      if (existente.getWriteError() != 0)
      {
        existente.close();
        return false;
      }
    }
    existente.close();

    arquivo = SD.open(nomeArquivo(), FILE_WRITE);
    if (!arquivo)
      return false;

    pronto = true;
    ultimoFlush = millis();
    return true;
  }

  bool salvarAmostra(const DadosTelemetria &dados, const char *estado)
  {
    if (!pronto || !CSV::imprimirLinha(arquivo, dados, estado))
      return false;

    if (millis() - ultimoFlush >= Configuracao::INTERVALO_FLUSH_SD_MS)
      return flush();
    return true;
  }

  bool flush()
  {
    if (!pronto)
      return false;

    arquivo.flush();
    ultimoFlush = millis();
    return arquivo.getWriteError() == 0;
  }

  bool finalizar()
  {
    if (!pronto)
      return false;

    const bool semErro = flush();
    arquivo.close();
    pronto = false;
    return semErro;
  }
};

#endif
