#ifndef MQTT_HPP
#define MQTT_HPP

#include <functional>
#include <string>
#include <vector>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "mqtt_client.h"

/**
 * @brief Classe para encapsular o cliente MQTT no ESP32 usando esp_mqtt_client.
 */
class MQTT {
public:
    using MqttCallback = std::function<void(const std::string& topico, const std::string& mensagem)>;

private:
    esp_mqtt_client_handle_t client;
    EventGroupHandle_t mqttEventGroup;
    MqttCallback userHandler;
    std::string brokerUri;
    std::vector<std::string> topicosInscritos;
    std::string bufferTopico;
    std::string bufferMensagem;

    static constexpr int MQTT_CONNECTED_BIT = BIT0;

    static void mqttEventHandler(void* handler_args, esp_event_base_t base,
                                 int32_t event_id, void* event_data);
    void handleEvent(esp_mqtt_event_handle_t event);

public:
    /**
     * @brief Construtor que configura e inicia a conexão com o broker MQTT.
     * @param broker Hostname (ex.: "broker.emqx.io") ou URI completa (ex.: "mqtt://broker.emqx.io").
     */
    explicit MQTT(const char* broker);

    /**
     * @brief Inscreve em um tópico MQTT, aguardando a conexão estar estabelecida.
     * @param topico Nome do tópico (case sensitive).
     */
    void sub(const char* topico);

    /**
     * @brief Registra a função de callback para tratar mensagens recebidas.
     * @param funcao Callback no formato void(const std::string& topico, const std::string& mensagem).
     */
    void subHandler(MqttCallback funcao);

    /**
     * @brief Publica uma mensagem em um tópico MQTT.
     * @param topico Nome do tópico de destino.
     * @param mensagem Conteúdo textual da mensagem.
     */
    void pub(const char* topico, const char* mensagem);

    /**
     * @brief Indica se o cliente está conectado ao broker MQTT.
     * @return true se conectado, false caso contrário.
     */
    bool estaConectado() const;
};

#endif // MQTT_HPP
