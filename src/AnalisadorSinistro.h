#ifndef ANALISADOR_SINISTRO_H
#define ANALISADOR_SINISTRO_H

#include "DadosTelemetria.h"
#include "Configuracao.h"
#include <math.h>

class AnalisadorSinistro
{
private:
  EstadoMoto estadoAtual;
  unsigned long tempoInicioQueda;
  unsigned long tempoInicioRecuperacao;
  bool recuperacaoEmCurso;
  bool impactoDuranteAlerta;

public:
  AnalisadorSinistro();

  // O tempoAtual (millis) é injetado, facilitando testes automatizados
  EstadoMoto verificar(const DadosTelemetria &dados, unsigned long tempoAtual);
  EstadoMoto getEstadoAtual() const;
  bool iniciarGravacao();
  bool marcarSinistroGravado();
};

#endif