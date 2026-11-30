#ifndef SENSOR_DISTANCIA_HPP
#define SENSOR_DISTANCIA_HPP

#include "driver/gpio.h"

/**
 * @brief Classe para leitura do sensor ultrassônico HC-SR04 no ESP32.
 */
class SensorDistancia {
private:
    gpio_num_t pinoTrig;
    gpio_num_t pinoEcho;

    static constexpr int64_t TIMEOUT_US = 30000;        // 30 ms (~5,1 m máximo)
    static constexpr float VELOCIDADE_SOM_CM_US = 0.0343f;

public:
    /**
     * @brief Construtor do sensor de distância.
     * @param trig Pino GPIO conectado ao TRIG do HC-SR04 (padrão: GPIO 5).
     * @param echo Pino GPIO conectado ao ECHO do HC-SR04 (padrão: GPIO 18, usar divisor de tensão 5V->3.3V).
     */
    SensorDistancia(gpio_num_t trig = GPIO_NUM_5, gpio_num_t echo = GPIO_NUM_18);

    /**
     * @brief Realiza uma leitura única de distância em centímetros.
     * @return Distância medida em cm, ou -1.0f em caso de timeout.
     */
    float le();

    /**
     * @brief Realiza múltiplas leituras e retorna a média das medições válidas.
     * @param amostras Quantidade de amostras a coletar.
     * @return Média das distâncias em cm, ou -1.0f se nenhuma leitura for válida.
     */
    float leMedia(int amostras = 5);
};

#endif // SENSOR_DISTANCIA_HPP
