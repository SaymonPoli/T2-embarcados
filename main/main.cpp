#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "SensorDistancia.hpp"

static const char* TAG = "MAIN";

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Iniciando teste da Fase 1 - SensorDistancia (HC-SR04)");

    SensorDistancia meuSensor = SensorDistancia();

    while (true) {
        float distancia = meuSensor.le();

        if (distancia < 0.0f) {
            ESP_LOGW(TAG, "Timeout na leitura do sensor HC-SR04");
        } else {
            ESP_LOGI(TAG, "Distancia medida: %.2f cm", distancia);
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
