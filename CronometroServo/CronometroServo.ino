#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>

#include "Pagina.h"

constexpr uint8_t PINO_SERVO = 18;
constexpr uint32_t PULSO_ZERO_US = 1200;
constexpr uint32_t PULSO_AVANCO_US = 1800;
constexpr uint32_t FREQUENCIA_PWM_HZ = 50;
constexpr uint8_t BITS_PWM = 14;
constexpr uint32_t MAX_CENTISEGUNDOS = 99999;
constexpr char REDE_WIFI[] = "Cronometro-Servo";
constexpr char SENHA_WIFI[] = "servo1234";

WebServer servidor(80);
esp_timer_handle_t temporizador = nullptr;
portMUX_TYPE trava = portMUX_INITIALIZER_UNLOCKED;

struct Estado {
  bool pronto;
  uint32_t duracaoMs;
  int64_t fimUs;
};

Estado estado{};

Estado lerEstado() {
  portENTER_CRITICAL(&trava);
  const Estado copia = estado;
  portEXIT_CRITICAL(&trava);
  return copia;
}

void gravarEstado(bool pronto, uint32_t duracaoMs, int64_t fimUs) {
  portENTER_CRITICAL(&trava);
  estado = {pronto, duracaoMs, fimUs};
  portEXIT_CRITICAL(&trava);
}

bool posicionarServo(uint32_t pulsoUs) {
  constexpr uint32_t periodoUs = 1000000 / FREQUENCIA_PWM_HZ;
  const uint32_t duty = (pulsoUs * (1UL << BITS_PWM) + periodoUs / 2) / periodoUs;
  return ledcWrite(PINO_SERVO, duty);
}

void voltarAoZero(void *) {
  const bool voltou = posicionarServo(PULSO_ZERO_US);
  const Estado anterior = lerEstado();
  gravarEstado(voltou, anterior.duracaoMs, 0);
}

uint32_t lerCentisegundos(const String &entrada) {
  if (entrada.isEmpty() || entrada.length() > 5) {
    return 0;
  }
  uint32_t valor = 0;
  for (const char caractere : entrada) {
    if (caractere < '0' || caractere > '9') {
      return 0;
    }
    valor = valor * 10 + (caractere - '0');
  }
  return valor <= MAX_CENTISEGUNDOS ? valor : 0;
}

void responderEstado() {
  const Estado atual = lerEstado();
  const int64_t restanteUs = atual.fimUs - esp_timer_get_time();
  const unsigned long restanteMs = restanteUs > 0 ? (restanteUs + 999) / 1000 : 0;
  char json[120];
  snprintf(json, sizeof(json),
           "{\"pronto\":%s,\"ativo\":%s,\"duracaoMs\":%lu,\"restanteMs\":%lu}",
           atual.pronto ? "true" : "false", atual.fimUs != 0 ? "true" : "false",
           static_cast<unsigned long>(atual.duracaoMs), restanteMs);
  servidor.sendHeader("Cache-Control", "no-store");
  servidor.send(200, "application/json", json);
}

void iniciarCiclo() {
  const uint32_t centisegundos = lerCentisegundos(servidor.arg("centisegundos"));
  if (centisegundos == 0) {
    servidor.send(400, "text/plain; charset=utf-8", "Use um tempo de 0,01 a 999,99 segundos.");
    return;
  }

  const Estado anterior = lerEstado();
  if (!anterior.pronto) {
    servidor.send(503, "text/plain; charset=utf-8", "Controle do servo indisponível. Confira o monitor serial.");
    return;
  }
  if (anterior.fimUs != 0) {
    servidor.send(409, "text/plain; charset=utf-8", "Já tem uma contagem em andamento.");
    return;
  }
  if (!posicionarServo(PULSO_AVANCO_US)) {
    Serial.println("Falha ao enviar o PWM de avanço.");
    gravarEstado(posicionarServo(PULSO_ZERO_US), anterior.duracaoMs, 0);
    servidor.send(503, "text/plain; charset=utf-8", "Falha ao acionar o servo.");
    return;
  }

  const uint32_t duracaoMs = centisegundos * 10;
  const uint64_t duracaoUs = duracaoMs * 1000ULL;
  gravarEstado(true, duracaoMs, esp_timer_get_time() + static_cast<int64_t>(duracaoUs));
  if (esp_timer_start_once(temporizador, duracaoUs) != ESP_OK) {
    gravarEstado(posicionarServo(PULSO_ZERO_US), anterior.duracaoMs, 0);
    Serial.println("Falha ao armar o temporizador.");
    servidor.send(503, "text/plain; charset=utf-8", "Falha ao iniciar a contagem.");
    return;
  }
  responderEstado();
}

void setup() {
  Serial.begin(115200);

  esp_timer_create_args_t configuracao{};
  configuracao.callback = voltarAoZero;
  configuracao.dispatch_method = ESP_TIMER_TASK;
  configuracao.name = "retorno-servo";

  const bool pwmPronto = ledcAttach(PINO_SERVO, FREQUENCIA_PWM_HZ, BITS_PWM) &&
                         posicionarServo(PULSO_ZERO_US);
  const bool timerPronto = esp_timer_create(&configuracao, &temporizador) == ESP_OK;
  gravarEstado(pwmPronto && timerPronto, 0, 0);
  if (!pwmPronto || !timerPronto) {
    Serial.println("Falha ao configurar PWM ou temporizador. Confira o GPIO e a placa selecionada.");
  }

  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(REDE_WIFI, SENHA_WIFI)) {
    Serial.println("Falha ao criar a rede Wi-Fi.");
    return;
  }

  servidor.on("/", HTTP_GET, [] {
    servidor.send_P(200, "text/html; charset=utf-8", PAGINA);
  });
  servidor.on("/api/estado", HTTP_GET, responderEstado);
  servidor.on("/api/iniciar", HTTP_POST, iniciarCiclo);
  servidor.begin();

  Serial.print("Cronômetro disponível em http://");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  servidor.handleClient();
  delay(1);
}
