#ifndef ARMAZENAMENTO_SD_H
#define ARMAZENAMENTO_SD_H

#include <Arduino.h>
#include <SD.h>
#include <string.h>
#include "CSV.h"
#include "BufferCircular.h"
#include "Configuracao.h"
#include "LogRemoto.h"

class ArmazenamentoSD
{
private:
  File arquivo;
  bool pronto = false;
  bool arquivoAberto = false;
  uint32_t ultimoFlush = 0;

  bool abrirArquivoLog()
  {
    static const char *CAMINHO_LOG = "/LOG.CSV";
    bool escreverCabecalho = !SD.exists(CAMINHO_LOG);

    if (!escreverCabecalho)
    {
      File existente = SD.open(CAMINHO_LOG, FILE_READ);
      if (!existente)
        return false;

      escreverCabecalho = existente.size() == 0;
      if (!escreverCabecalho)
      {
        char primeiraLinha[256];
        const size_t tamanho = existente.readBytesUntil('\n', primeiraLinha, sizeof(primeiraLinha) - 1);
        primeiraLinha[tamanho] = '\0';
        if (tamanho > 0 && primeiraLinha[tamanho - 1] == '\r')
          primeiraLinha[tamanho - 1] = '\0';

        if (strcmp(primeiraLinha, CSV::cabecalho()) != 0)
        {
          existente.close();
          logRemoto.println("ERRO: LOG.CSV existente nao possui o cabecalho esperado. Preserve o arquivo e renomeie-o antes do proximo sinistro.");
          return false;
        }
      }
      existente.close();
    }

    arquivo = SD.open(CAMINHO_LOG, FILE_APPEND);
    if (!arquivo)
      return false;
    arquivoAberto = true;

    if (escreverCabecalho)
    {
      if (!CSV::imprimirCabecalho(arquivo))
      {
        arquivo.close();
        arquivoAberto = false;
        return false;
      }

      arquivo.flush();
      if (arquivo.getWriteError() != 0 || arquivo.size() == 0)
      {
        arquivo.close();
        arquivoAberto = false;
        return false;
      }
    }

    logRemoto.println("Gravando sinistro em /LOG.CSV");
    ultimoFlush = millis();
    return true;
  }

public:
  bool iniciar(uint8_t pinoCS)
  {
    if (!SD.begin(pinoCS))
      return false;

    pronto = true;
    return true;
  }

  bool salvarBuffer(const BufferCircular &buffer)
  {
    if (!pronto || arquivoAberto || !abrirArquivoLog())
      return false;

    for (int i = 0; i < buffer.getTamanho(); ++i)
    {
      DadosTelemetria dados;
      EstadoMoto estado;
      if (!buffer.obterAmostra(i, dados, estado) ||
          !CSV::imprimirLinha(
              arquivo,
              dados,
              textoEstado(estado),
              i == buffer.getTamanho() - 1 ? "CONFIRMACAO" : "PRE_EVENTO"))
        return false;
    }

    return flush();
  }

  bool salvarAmostra(const DadosTelemetria &dados, EstadoMoto estado, const char *fase)
  {
    if (!pronto || !arquivoAberto ||
        !CSV::imprimirLinha(arquivo, dados, textoEstado(estado), fase))
      return false;

    if (millis() - ultimoFlush >= Configuracao::INTERVALO_FLUSH_SD_MS)
      return flush();
    return true;
  }

  bool flush()
  {
    if (!pronto || !arquivoAberto)
      return false;

    arquivo.flush();
    ultimoFlush = millis();
    return arquivo.getWriteError() == 0;
  }

  bool finalizar()
  {
    if (!pronto || !arquivoAberto)
      return false;

    const bool semErro = flush();
    arquivo.close();
    arquivoAberto = false;
    return semErro;
  }
};

#endif
