#ifndef LOG_REMOTO_H
#define LOG_REMOTO_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "Configuracao.h"

static const char PAGINA_LOG_REMOTO[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="pt-BR">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Caixa Preta - Logs</title>
  <style>
    body { margin: 1rem; background: #111827; color: #e5e7eb; font: 16px system-ui, sans-serif; }
    h1 { font-size: 1.25rem; }
    #status { color: #9ca3af; }
    pre { height: 75vh; overflow: auto; padding: 1rem; background: #030712; white-space: pre-wrap; overflow-wrap: anywhere; }
  </style>
</head>
<body>
  <h1>Monitor da Caixa Preta</h1>
  <div id="status">Conectando...</div>
  <pre id="logs"></pre>
  <script>
    const output = document.getElementById('logs');
    const status = document.getElementById('status');
    async function atualizar() {
      try {
        const resposta = await fetch('/logs', { cache: 'no-store' });
        if (!resposta.ok) throw new Error('HTTP ' + resposta.status);
        output.textContent = await resposta.text();
        output.scrollTop = output.scrollHeight;
        status.textContent = 'Conectado - atualizando a cada segundo';
      } catch (erro) {
        status.textContent = 'Sem conexao com o ESP32. Tentando novamente...';
      }
    }
    atualizar();
    setInterval(atualizar, 1000);
  </script>
</body>
</html>
)rawliteral";

class LogRemoto : public Print
{
private:
  static const uint8_t QUANTIDADE_LINHAS = 64;
  static const size_t TAMANHO_LINHA = 256;

  WebServer servidor{80};
  char linhas[QUANTIDADE_LINHAS][TAMANHO_LINHA] = {};
  char linhaAtual[TAMANHO_LINHA] = {};
  uint8_t proximaLinha = 0;
  uint8_t linhasDisponiveis = 0;
  size_t tamanhoAtual = 0;
  bool linhaTruncada = false;
  bool iniciado = false;

  void concluirLinha()
  {
    if (linhaTruncada && tamanhoAtual >= 3)
    {
      linhaAtual[tamanhoAtual - 3] = '.';
      linhaAtual[tamanhoAtual - 2] = '.';
      linhaAtual[tamanhoAtual - 1] = '.';
    }
    linhaAtual[tamanhoAtual] = '\0';
    memcpy(linhas[proximaLinha], linhaAtual, tamanhoAtual + 1);
    proximaLinha = (proximaLinha + 1) % QUANTIDADE_LINHAS;
    if (linhasDisponiveis < QUANTIDADE_LINHAS)
      ++linhasDisponiveis;
    tamanhoAtual = 0;
    linhaTruncada = false;
  }

  void servirLogs()
  {
    String resposta;
    const size_t capacidadeMaxima =
        (static_cast<size_t>(linhasDisponiveis) + (tamanhoAtual > 0 ? 1 : 0)) * TAMANHO_LINHA;
    if (!resposta.reserve(capacidadeMaxima))
    {
      servidor.send(500, "text/plain; charset=utf-8", "Sem memoria para preparar os logs");
      return;
    }
    const uint8_t primeiraLinha =
        (proximaLinha + QUANTIDADE_LINHAS - linhasDisponiveis) % QUANTIDADE_LINHAS;
    for (uint8_t i = 0; i < linhasDisponiveis; ++i)
    {
      const uint8_t indice = (primeiraLinha + i) % QUANTIDADE_LINHAS;
      resposta += linhas[indice];
      resposta += '\n';
    }
    if (tamanhoAtual > 0)
    {
      resposta += linhaAtual;
      resposta += '\n';
    }
    servidor.send(200, "text/plain; charset=utf-8", resposta);
  }

public:
  bool begin()
  {
    Serial.begin(115200);
    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(Configuracao::WIFI_LOG_SSID, Configuracao::WIFI_LOG_SENHA))
      return false;

    servidor.on("/", HTTP_GET, [this]()
                { servidor.send_P(200, "text/html; charset=utf-8", PAGINA_LOG_REMOTO); });
    servidor.on("/logs", HTTP_GET, [this]()
                { servirLogs(); });
    servidor.onNotFound([this]()
                        { servidor.send(404, "text/plain; charset=utf-8", "Nao encontrado"); });
    servidor.begin();
    iniciado = true;
    print("Wi-Fi AP: ");
    println(Configuracao::WIFI_LOG_SSID);
    print("Acesse http://");
    println(WiFi.softAPIP());
    return true;
  }

  void handleClient()
  {
    if (iniciado)
      servidor.handleClient();
  }

  int printf(const char *formato, ...)
  {
    char buffer[TAMANHO_LINHA];
    va_list argumentos;
    va_start(argumentos, formato);
    const int tamanho = vsnprintf(buffer, sizeof(buffer), formato, argumentos);
    va_end(argumentos);

    if (tamanho < 0)
      return tamanho;
    Print::write(reinterpret_cast<const uint8_t *>(buffer),
                 static_cast<size_t>(tamanho) < sizeof(buffer) ? static_cast<size_t>(tamanho) : sizeof(buffer) - 1);
    return tamanho;
  }

  size_t write(uint8_t valor) override
  {
    const size_t escrito = Serial.write(valor);
    if (valor == '\r')
      return escrito;
    if (valor == '\n')
    {
      concluirLinha();
      return escrito;
    }
    if (tamanhoAtual < sizeof(linhaAtual) - 1)
      linhaAtual[tamanhoAtual++] = static_cast<char>(valor);
    else
      linhaTruncada = true;
    return escrito;
  }
};

extern LogRemoto logRemoto;

#endif
