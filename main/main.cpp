#include <algorithm>
#include <cstdio>
#include <string>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "SensorDistancia.hpp"
#include "WIFI.hpp"
#include "MQTT.hpp"

static const char* TAG = "MAIN";

// ============================================================================
// CONFIGURAÇÕES DE REDE E TÓPICOS MQTT (ajustar antes de gravar no ESP32)
// ============================================================================
static const char* WIFI_SSID   = "rede";
static const char* WIFI_SENHA  = "senha";
static const char* MQTT_BROKER = "broker.emqx.io";
static const char* TOPICO_CMD  = "grupo123456_comandos";
static const char* TOPICO_RESP = "grupo123456_tanque";

// ============================================================================
// CONSTANTES GEOMÉTRICAS DA MAQUETE (calibrar com as medidas reais do tanque)
// ============================================================================
// H: distância medida do sensor HC-SR04 até o fundo do tanque vazio (em cm)
static constexpr float ALTURA_SENSOR_FUNDO_CM = 30.0f;
// Altura útil máxima da coluna de água (em cm)
static constexpr float ALTURA_MAX_AGUA_CM     = 25.0f;
// A: área da seção transversal do tanque (em cm^2).
// Retangular: largura * comprimento | Cilíndrico: PI * r^2
static constexpr float AREA_BASE_CM2          = 400.0f;

// ============================================================================
// OBJETOS GLOBAIS DO SISTEMA
// ============================================================================
static SensorDistancia* g_sensor = nullptr;
static MQTT*            g_mqtt   = nullptr;
static SemaphoreHandle_t g_sensorMutex = nullptr;

/**
 * @brief Remove espaços e quebras de linha (\r, \n, \t) do início e fim da string.
 */
static std::string limparTexto(const std::string& texto) {
    const std::string espacos = " \t\r\n";
    size_t inicio = texto.find_first_not_of(espacos);
    if (inicio == std::string::npos) {
        return "";
    }
    size_t fim = texto.find_last_not_of(espacos);
    return texto.substr(inicio, fim - inicio + 1);
}

/**
 * @brief Lê a distância do sensor com exclusão mútua entre tasks do FreeRTOS.
 * @return Distância média em cm, ou -1.0f em caso de erro/timeout.
 */
static float lerDistanciaSegura() {
    if (!g_sensor || !g_sensorMutex) {
        return -1.0f;
    }

    float distancia = -1.0f;
    if (xSemaphoreTake(g_sensorMutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
        distancia = g_sensor->leMedia(3);
        xSemaphoreGive(g_sensorMutex);
    }
    return distancia;
}

/**
 * @brief Converte a distância medida pelo sensor (d) em altura da coluna de água (h = H - d).
 */
static float calcularAlturaAgua(float distanciaSensorCm) {
    float altura = ALTURA_SENSOR_FUNDO_CM - distanciaSensorCm;
    if (altura < 0.0f) {
        return 0.0f;
    }
    if (altura > ALTURA_MAX_AGUA_CM) {
        return ALTURA_MAX_AGUA_CM;
    }
    return altura;
}

/**
 * @brief Calcula o volume de água em litros a partir da altura da coluna (V = A * h / 1000).
 */
static float calcularVolumeLitros(float alturaAguaCm) {
    float volumeCm3 = AREA_BASE_CM2 * alturaAguaCm;
    return volumeCm3 / 1000.0f;
}

/**
 * @brief Callback responsável por tratar comandos recebidos via MQTT.
 */
static void minhaFuncao(const std::string& topico, const std::string& mensagem) {
    if (!g_mqtt) {
        return;
    }

    std::string cmd = limparTexto(mensagem);
    ESP_LOGI(TAG, "Comando recebido em [%s]: '%s'", topico.c_str(), cmd.c_str());

    char buffer[128];

    if (cmd == "leia altura") {
        float distancia = lerDistanciaSegura();
        if (distancia < 0.0f) {
            g_mqtt->pub(TOPICO_RESP, "Erro: falha na leitura do sensor ultrassonico.");
            return;
        }
        float altura = calcularAlturaAgua(distancia);
        std::snprintf(buffer, sizeof(buffer), "Altura da agua: %.2f cm", altura);
        g_mqtt->pub(TOPICO_RESP, buffer);
    } else if (cmd == "leia litros") {
        float distancia = lerDistanciaSegura();
        if (distancia < 0.0f) {
            g_mqtt->pub(TOPICO_RESP, "Erro: falha na leitura do sensor ultrassonico.");
            return;
        }
        float altura = calcularAlturaAgua(distancia);
        float litros = calcularVolumeLitros(altura);
        std::snprintf(buffer, sizeof(buffer), "Volume de agua: %.2f litros", litros);
        g_mqtt->pub(TOPICO_RESP, buffer);
    } else if (cmd == "leia distancia") {
        float distancia = lerDistanciaSegura();
        if (distancia < 0.0f) {
            g_mqtt->pub(TOPICO_RESP, "Erro: falha na leitura do sensor ultrassonico.");
            return;
        }
        std::snprintf(buffer, sizeof(buffer), "Distancia ate a agua: %.2f cm", distancia);
        g_mqtt->pub(TOPICO_RESP, buffer);
    } else {
        std::snprintf(buffer, sizeof(buffer),
                      "Comando invalido: '%s'. Use: 'leia altura', 'leia litros' ou 'leia distancia'.",
                      cmd.c_str());
        g_mqtt->pub(TOPICO_RESP, buffer);
    }
}

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "Iniciando sistema de monitoramento de tanque IoT (T2)");

    g_sensorMutex = xSemaphoreCreateMutex();

    // 1. Inicializar sensor de distância HC-SR04
    SensorDistancia meuSensor = SensorDistancia();
    g_sensor = &meuSensor;

    // 2. Conectar ao Wi-Fi
    WIFI meuWiFi = WIFI(WIFI_SSID, WIFI_SENHA);

    // 3. Conectar ao broker MQTT
    MQTT meuMqtt = MQTT(MQTT_BROKER);
    g_mqtt = &meuMqtt;

    // 4. Registrar handler de comandos e inscrever no tópico de comandos
    meuMqtt.subHandler(minhaFuncao);
    meuMqtt.sub(TOPICO_CMD);

    ESP_LOGI(TAG, "Sistema pronto. Aguardando comandos em '%s'...", TOPICO_CMD);

    // 5. Loop contínuo de monitoramento e log serial
    while (true) {
        float distancia = lerDistanciaSegura();
        if (distancia < 0.0f) {
            ESP_LOGW(TAG, "Timeout na leitura do sensor HC-SR04");
        } else {
            float altura = calcularAlturaAgua(distancia);
            float litros = calcularVolumeLitros(altura);
            ESP_LOGI(TAG, "Monitoramento -> Distancia: %.2f cm | Altura: %.2f cm | Volume: %.2f L",
                     distancia, altura, litros);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
