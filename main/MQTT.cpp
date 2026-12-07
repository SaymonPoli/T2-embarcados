#include "MQTT.hpp"

#include <algorithm>
#include "esp_log.h"

static const char* TAG = "MQTT";

MQTT::MQTT(const char* broker)
    : client(nullptr),
      mqttEventGroup(nullptr),
      userHandler(nullptr) {
    std::string raw(broker ? broker : "");
    if (raw.find("://") == std::string::npos) {
        brokerUri = "mqtt://" + raw;
    } else {
        brokerUri = raw;
    }

    mqttEventGroup = xEventGroupCreate();

    esp_mqtt_client_config_t mqtt_cfg = {};
    mqtt_cfg.broker.address.uri = brokerUri.c_str();

    client = esp_mqtt_client_init(&mqtt_cfg);
    ESP_ERROR_CHECK(esp_mqtt_client_register_event(
        client, static_cast<esp_mqtt_event_id_t>(ESP_EVENT_ANY_ID),
        &MQTT::mqttEventHandler, this));
    ESP_ERROR_CHECK(esp_mqtt_client_start(client));

    ESP_LOGI(TAG, "Cliente MQTT iniciado para '%s'", brokerUri.c_str());
}

void MQTT::mqttEventHandler(void* handler_args, esp_event_base_t base,
                            int32_t event_id, void* event_data) {
    MQTT* self = static_cast<MQTT*>(handler_args);
    esp_mqtt_event_handle_t event = static_cast<esp_mqtt_event_handle_t>(event_data);
    self->handleEvent(event);
}

void MQTT::handleEvent(esp_mqtt_event_handle_t event) {
    switch (event->event_id) {
        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "Conectado ao broker MQTT.");
            xEventGroupSetBits(mqttEventGroup, MQTT_CONNECTED_BIT);
            // Reinscreve em tópicos já solicitados em caso de reconexão
            for (const auto& topico : topicosInscritos) {
                esp_mqtt_client_subscribe(client, topico.c_str(), 0);
            }
            break;

        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGW(TAG, "Desconectado do broker MQTT.");
            xEventGroupClearBits(mqttEventGroup, MQTT_CONNECTED_BIT);
            break;

        case MQTT_EVENT_SUBSCRIBED:
            ESP_LOGI(TAG, "Inscricao confirmada (msg_id=%d).", event->msg_id);
            break;

        case MQTT_EVENT_DATA: {
            if (event->current_data_offset == 0) {
                bufferTopico.assign(event->topic, event->topic_len);
                bufferMensagem.clear();
            }
            bufferMensagem.append(event->data, event->data_len);

            bool mensagemCompleta =
                (event->current_data_offset + event->data_len) >= event->total_data_len;
            if (mensagemCompleta && userHandler) {
                userHandler(bufferTopico, bufferMensagem);
            }
            break;
        }

        case MQTT_EVENT_ERROR:
            ESP_LOGE(TAG, "Erro no cliente MQTT.");
            break;

        default:
            break;
    }
}

void MQTT::sub(const char* topico) {
    if (!topico) {
        return;
    }

    // Garante que a inscrição só ocorra após MQTT_EVENT_CONNECTED
    xEventGroupWaitBits(mqttEventGroup, MQTT_CONNECTED_BIT,
                        pdFALSE, pdFALSE, portMAX_DELAY);

    std::string topicoStr(topico);
    if (std::find(topicosInscritos.begin(), topicosInscritos.end(), topicoStr) == topicosInscritos.end()) {
        topicosInscritos.push_back(topicoStr);
    }

    int msg_id = esp_mqtt_client_subscribe(client, topico, 0);
    ESP_LOGI(TAG, "Subscribe enviado para '%s' (msg_id=%d)", topico, msg_id);
}

void MQTT::subHandler(MqttCallback funcao) {
    userHandler = std::move(funcao);
}

void MQTT::pub(const char* topico, const char* mensagem) {
    if (!topico || !mensagem) {
        return;
    }

    xEventGroupWaitBits(mqttEventGroup, MQTT_CONNECTED_BIT,
                        pdFALSE, pdFALSE, portMAX_DELAY);

    int msg_id = esp_mqtt_client_publish(client, topico, mensagem, 0, 1, 0);
    ESP_LOGI(TAG, "Publish em '%s' (msg_id=%d): %s", topico, msg_id, mensagem);
}

bool MQTT::estaConectado() const {
    if (!mqttEventGroup) {
        return false;
    }
    return (xEventGroupGetBits(mqttEventGroup) & MQTT_CONNECTED_BIT) != 0;
}
