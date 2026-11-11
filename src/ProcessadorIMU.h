#ifndef PROCESSADOR_IMU_H
#define PROCESSADOR_IMU_H

#include <math.h>
#include "DadosTelemetria.h"

class ProcessadorIMU
{
private:
  float cima0[3] = {0.0f, 0.0f, 1.0f};
  float frente0[3] = {0.0f, 1.0f, 0.0f};
  float direita0[3] = {1.0f, 0.0f, 0.0f};

  float axFiltrado = 0.0f, ayFiltrado = 0.0f, azFiltrado = 0.0f;
  float gxFiltrado = 0.0f, gyFiltrado = 0.0f, gzFiltrado = 0.0f;
  bool filtroInicializado = false;

  static float produtoEscalar(const float a[3], const float b[3])
  {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
  }

  static void produtoVetorial(const float a[3], const float b[3], float resultado[3])
  {
    resultado[0] = a[1] * b[2] - a[2] * b[1];
    resultado[1] = a[2] * b[0] - a[0] * b[2];
    resultado[2] = a[0] * b[1] - a[1] * b[0];
  }

  static bool normalizar(float vetor[3])
  {
    const float norma = sqrtf(produtoEscalar(vetor, vetor));
    if (norma < 1e-6f)
      return false;

    for (int i = 0; i < 3; ++i)
      vetor[i] /= norma;
    return true;
  }

  bool montarFrente(const float eixo[3])
  {
    const float projecao = produtoEscalar(eixo, cima0);
    float frente[3] = {
        eixo[0] - projecao * cima0[0],
        eixo[1] - projecao * cima0[1],
        eixo[2] - projecao * cima0[2]};

    if (sqrtf(produtoEscalar(frente, frente)) < 0.3f || !normalizar(frente))
      return false;

    for (int i = 0; i < 3; ++i)
      frente0[i] = frente[i];
    return true;
  }

public:
  bool calibrar(const float aceleracaoMedia[3], const float eixoFrente[3])
  {
    for (int i = 0; i < 3; ++i)
      cima0[i] = aceleracaoMedia[i];
    if (!normalizar(cima0))
      return false;

    const float eixosAlternativos[3][3] = {{0, 1, 0}, {0, 0, 1}, {1, 0, 0}};
    bool frenteValida = montarFrente(eixoFrente);
    for (int i = 0; i < 3 && !frenteValida; ++i)
      frenteValida = montarFrente(eixosAlternativos[i]);
    if (!frenteValida)
      return false;

    produtoVetorial(frente0, cima0, direita0);
    if (!normalizar(direita0))
      return false;

    axFiltrado = aceleracaoMedia[0];
    ayFiltrado = aceleracaoMedia[1];
    azFiltrado = aceleracaoMedia[2];
    filtroInicializado = true;
    return true;
  }

  DadosTelemetria processar(DadosTelemetria dados)
  {
    const float alphaAceleracao = 0.20f;
    const float alphaGiro = 0.20f;

    if (!filtroInicializado)
    {
      axFiltrado = dados.ax;
      ayFiltrado = dados.ay;
      azFiltrado = dados.az;
      gxFiltrado = dados.gx;
      gyFiltrado = dados.gy;
      gzFiltrado = dados.gz;
      filtroInicializado = true;
    }
    else
    {
      axFiltrado = alphaAceleracao * dados.ax + (1.0f - alphaAceleracao) * axFiltrado;
      ayFiltrado = alphaAceleracao * dados.ay + (1.0f - alphaAceleracao) * ayFiltrado;
      azFiltrado = alphaAceleracao * dados.az + (1.0f - alphaAceleracao) * azFiltrado;
      gxFiltrado = alphaGiro * dados.gx + (1.0f - alphaGiro) * gxFiltrado;
      gyFiltrado = alphaGiro * dados.gy + (1.0f - alphaGiro) * gyFiltrado;
      gzFiltrado = alphaGiro * dados.gz + (1.0f - alphaGiro) * gzFiltrado;
    }

    // O impacto usa a leitura instantanea para preservar picos curtos.
    dados.gTotal = sqrtf(dados.ax * dados.ax + dados.ay * dados.ay + dados.az * dados.az) / 9.80665f;
    dados.giroTotal = sqrtf(gxFiltrado * gxFiltrado + gyFiltrado * gyFiltrado + gzFiltrado * gzFiltrado);

    const float aceleracao[3] = {axFiltrado, ayFiltrado, azFiltrado};
    const float norma = sqrtf(produtoEscalar(aceleracao, aceleracao));
    if (norma >= 0.01f)
    {
      const float cima = produtoEscalar(aceleracao, cima0) / norma;
      const float direita = produtoEscalar(aceleracao, direita0) / norma;
      const float frente = produtoEscalar(aceleracao, frente0) / norma;
      dados.anguloLateral = atan2f(direita, cima) * 57.2957795f;
      dados.anguloFrontal = atan2f(frente, sqrtf(direita * direita + cima * cima)) * 57.2957795f;
    }
    else
    {
      dados.anguloLateral = 0.0f;
      dados.anguloFrontal = 0.0f;
    }

    dados.movimentoFrontal = produtoEscalar(aceleracao, frente0);
    if (dados.anguloLateral > 25.0f)
      dados.lateralTexto = "Esquerda forte";
    else if (dados.anguloLateral > 10.0f)
      dados.lateralTexto = "Esquerda";
    else if (dados.anguloLateral < -25.0f)
      dados.lateralTexto = "Direita forte";
    else if (dados.anguloLateral < -10.0f)
      dados.lateralTexto = "Direita";
    else
      dados.lateralTexto = "Reto";

    if (dados.movimentoFrontal > 1.2f)
      dados.frontalTexto = "Acelerando";
    else if (dados.movimentoFrontal < -1.2f)
      dados.frontalTexto = "Freando";
    else
      dados.frontalTexto = "Estavel";

    return dados;
  }
};

#endif
