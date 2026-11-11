#pragma once
#include "DadosTelemetria.h"

class BufferCircular
{
private:
  static const int TAMANHO = 100;
  DadosTelemetria amostras[TAMANHO];
  int indiceAtual = 0;
  int quantidade = 0;

public:
  void adicionar(const DadosTelemetria &dados)
  {
    amostras[indiceAtual] = dados;
    indiceAtual = (indiceAtual + 1) % TAMANHO;
    if (quantidade < TAMANHO)
      ++quantidade;
  }

  bool obterAmostra(int indice, DadosTelemetria &dados) const
  {
    if (indice < 0 || indice >= quantidade)
      return false;

    const int indiceMaisAntigo = (quantidade == TAMANHO) ? indiceAtual : 0;
    dados = amostras[(indiceMaisAntigo + indice) % TAMANHO];
    return true;
  }

  int getTamanho() const { return quantidade; }
  int getCapacidade() const { return TAMANHO; }
};