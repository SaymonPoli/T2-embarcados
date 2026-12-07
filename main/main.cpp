#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "SensorDistancia.hpp"
#include "WIFI.hpp"

static const char* TAG = "MAIN";

// Credenciais Wi-Fi (substituir pelas da rede de teste)
static const char* WIFI_SSID  = "rede";
static const char* WIFI_SENHA = "senha";

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Iniciando teste da Fase 2 - SensorDistancia + WIFI");

    SensorDistancia meuSensor = SensorDistancia();
    WIFI meuWiFi = WIFI(WIFI_SSID, WIFI_SENHA);

    if (!meuWiFi.estaConectado()) {
        ESP_LOGE(TAG, "Wi-Fi nao conectado. Verifique SSID e senha.");
    }

    while (true) {
        float distancia = meuSensor.le();

        if (distancia < 0.0f) {
            ESP_LOGW(TAG, "Timeout na leitura do sensor HC-SR04");
        } else {
            ESP_LOGI(TAG, "Distancia medida: %.2f cm (Wi-Fi: %s)",
                     distancia, meuWiFi.estaConectado() ? "ON" : "OFF");
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
