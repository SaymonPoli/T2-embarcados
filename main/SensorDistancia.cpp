#include "SensorDistancia.hpp"

#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

SensorDistancia::SensorDistancia(gpio_num_t trig, gpio_num_t echo)
    : pinoTrig(trig), pinoEcho(echo) {
    gpio_config_t io_conf_trig = {};
    io_conf_trig.pin_bit_mask = (1ULL << pinoTrig);
    io_conf_trig.mode = GPIO_MODE_OUTPUT;
    io_conf_trig.pull_up_en = GPIO_PULLUP_DISABLE;
    io_conf_trig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf_trig.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&io_conf_trig);
    gpio_set_level(pinoTrig, 0);

    gpio_config_t io_conf_echo = {};
    io_conf_echo.pin_bit_mask = (1ULL << pinoEcho);
    io_conf_echo.mode = GPIO_MODE_INPUT;
    io_conf_echo.pull_up_en = GPIO_PULLUP_DISABLE;
    io_conf_echo.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf_echo.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&io_conf_echo);
}

float SensorDistancia::le() {
    // Garante nível baixo antes do disparo
    gpio_set_level(pinoTrig, 0);
    esp_rom_delay_us(2);

    // Pulso de 10 us no pino TRIG
    gpio_set_level(pinoTrig, 1);
    esp_rom_delay_us(10);
    gpio_set_level(pinoTrig, 0);

    // Aguarda o sinal ECHO subir para nível alto
    int64_t inicioEspera = esp_timer_get_time();
    while (gpio_get_level(pinoEcho) == 0) {
        if ((esp_timer_get_time() - inicioEspera) > TIMEOUT_US) {
            return -1.0f;
        }
    }

    // Mede a duração do pulso em nível alto no pino ECHO
    int64_t inicioPulso = esp_timer_get_time();
    while (gpio_get_level(pinoEcho) == 1) {
        if ((esp_timer_get_time() - inicioPulso) > TIMEOUT_US) {
            return -1.0f;
        }
    }
    int64_t fimPulso = esp_timer_get_time();

    int64_t duracaoUs = fimPulso - inicioPulso;
    return (static_cast<float>(duracaoUs) * VELOCIDADE_SOM_CM_US) / 2.0f;
}

float SensorDistancia::leMedia(int amostras) {
    if (amostras <= 0) {
        return le();
    }

    float soma = 0.0f;
    int validas = 0;

    for (int i = 0; i < amostras; ++i) {
        float leitura = le();
        if (leitura >= 0.0f) {
            soma += leitura;
            ++validas;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    if (validas == 0) {
        return -1.0f;
    }

    return soma / static_cast<float>(validas);
}
