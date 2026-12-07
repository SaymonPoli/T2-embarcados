#include <stdio.h>
#include <string>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "SensorDistancia.hpp"
#include "WIFI.hpp"
#include "MQTT.hpp"

static const char* TAG = "MAIN";

// Credenciais Wi-Fi e tópicos MQTT de teste
static const char* WIFI_SSID   = "rede";
static const char* WIFI_SENHA  = "senha";
static const char* MQTT_BROKER = "broker.emqx.io";
static const char* TOPICO_CMD  = "grupo123456_comandos";
static const char* TOPICO_RESP = "grupo123456_tanque";

static void minhaFuncao(const std::string& topico, const std::string& mensagem) {
    ESP_LOGI(TAG, "Mensagem recebida em [%s]: '%s'", topico.c_str(), mensagem.c_str());
}

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Iniciando teste da Fase 3 - SensorDistancia + WIFI + MQTT");

    SensorDistancia meuSensor = SensorDistancia();
    WIFI meuWiFi = WIFI(WIFI_SSID, WIFI_SENHA);
    MQTT meuMqtt = MQTT(MQTT_BROKER);

    meuMqtt.subHandler(minhaFuncao);
    meuMqtt.sub(TOPICO_CMD);
    meuMqtt.pub(TOPICO_RESP, "hello");

    while (true) {
        float distancia = meuSensor.le();
        if (distancia >= 0.0f) {
            ESP_LOGI(TAG, "Distancia: %.2f cm", distancia);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
