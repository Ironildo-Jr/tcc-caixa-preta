#pragma once
#include "Configuracao.h"
#include "DadosTelemetria.h"

class BufferCircular
{
private:
  static const int TAMANHO = Configuracao::AMOSTRAS_PRE_SINISTRO;
  DadosTelemetria amostras[TAMANHO];
  EstadoMoto estados[TAMANHO];
  int indiceAtual = 0;
  int quantidade = 0;

public:
  void adicionar(const DadosTelemetria &dados, EstadoMoto estado)
  {
    amostras[indiceAtual] = dados;
    estados[indiceAtual] = estado;
    indiceAtual = (indiceAtual + 1) % TAMANHO;
    if (quantidade < TAMANHO)
      ++quantidade;
  }

  bool obterAmostra(int indice, DadosTelemetria &dados, EstadoMoto &estado) const
  {
    if (indice < 0 || indice >= quantidade)
      return false;

    const int indiceMaisAntigo = (quantidade == TAMANHO) ? indiceAtual : 0;
    const int indiceAmostra = (indiceMaisAntigo + indice) % TAMANHO;
    dados = amostras[indiceAmostra];
    estado = estados[indiceAmostra];
    return true;
  }

  int getTamanho() const { return quantidade; }
  int getCapacidade() const { return TAMANHO; }
};