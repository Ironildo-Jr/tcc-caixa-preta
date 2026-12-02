#include "AnalisadorSinistro.h"

AnalisadorSinistro::AnalisadorSinistro()
{
  estadoAtual = NORMAL;
  tempoInicioQueda = 0;
  tempoInicioRecuperacao = 0;
  recuperacaoEmCurso = false;
  impactoDuranteAlerta = false;
}

EstadoMoto AnalisadorSinistro::verificar(const DadosTelemetria &dados, unsigned long tempoAtual)
{
  float absLateral = fabs(dados.anguloLateral);
  float absFrontal = fabs(dados.anguloFrontal);
  float maiorInclinacao = (absFrontal > absLateral) ? absFrontal : absLateral;

  const bool inclinacaoSuspeita = maiorInclinacao > Configuracao::LIMITE_ANGULO_QUEDA_ALERTA;
  const bool inclinacaoConfirmada = maiorInclinacao > Configuracao::LIMITE_ANGULO_QUEDA_CONFIRMAR;
  const bool recuperouPosicao = maiorInclinacao < Configuracao::LIMITE_ANGULO_RECUPERAR;
  const bool impactoForte = dados.gTotal > Configuracao::LIMITE_IMPACTO_G;
  const bool giroBaixo = dados.giroTotal < Configuracao::LIMITE_GIRO_PARADO;

  // Máquina de estados do monitoramento e da gravacao do sinistro.
  switch (estadoAtual)
  {
  case NORMAL:
    if (inclinacaoSuspeita || impactoForte)
    {
      estadoAtual = ALERTA_QUEDA;
      tempoInicioQueda = tempoAtual;
      recuperacaoEmCurso = false;
      impactoDuranteAlerta = impactoForte;
    }
    break;

  case ALERTA_QUEDA:
    // Serial.println("Estado: ALERTA_QUEDA");
    if (impactoForte)
      impactoDuranteAlerta = true;

    // Validação de falso positivo (recuperação)
    if (recuperouPosicao)
    {
      if (!recuperacaoEmCurso)
      {
        tempoInicioRecuperacao = tempoAtual;
        recuperacaoEmCurso = true;
      }

      if (tempoAtual - tempoInicioRecuperacao >= Configuracao::TEMPO_RECUPERACAO_MS)
      {
        estadoAtual = NORMAL;
        impactoDuranteAlerta = false;
        recuperacaoEmCurso = false;
      }
    }
    else
    {
      recuperacaoEmCurso = false;
    }

    // Validação de confirmação de sinistro
    if (estadoAtual == ALERTA_QUEDA)
    {
      unsigned long tempoEmAlerta = tempoAtual - tempoInicioQueda;
      bool evidenciaForte = inclinacaoConfirmada || (impactoDuranteAlerta && inclinacaoSuspeita);

      if (tempoEmAlerta >= Configuracao::TEMPO_CONFIRMAR_QUEDA_MS && evidenciaForte && giroBaixo)
      {
        estadoAtual = ACIDENTE_CONFIRMADO;
      }
      else if (tempoEmAlerta >= Configuracao::TEMPO_CONFIRMAR_MAXIMO_MS && inclinacaoConfirmada)
      {
        estadoAtual = ACIDENTE_CONFIRMADO;
      }
    }
    break;

  case ACIDENTE_CONFIRMADO:
  case GRAVANDO_SINISTRO:
  case SINISTRO_GRAVADO:
    break;
  }

  return estadoAtual;
}

EstadoMoto AnalisadorSinistro::getEstadoAtual() const
{
  return estadoAtual;
}

bool AnalisadorSinistro::iniciarGravacao()
{
  if (estadoAtual != ACIDENTE_CONFIRMADO)
    return false;

  estadoAtual = GRAVANDO_SINISTRO;
  return true;
}

bool AnalisadorSinistro::marcarSinistroGravado()
{
  if (estadoAtual != GRAVANDO_SINISTRO)
    return false;

  estadoAtual = SINISTRO_GRAVADO;
  return true;
}