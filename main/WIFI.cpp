#include "WIFI.hpp"

#include <cstring>
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

static const char* TAG = "WIFI";

WIFI::WIFI(const char* ssid, const char* senha)
    : ssid(ssid ? ssid : ""),
      senha(senha ? senha : ""),
      wifiEventGroup(nullptr),
      tentativasReconexao(0),
      conectado(false) {
    inicializa();
}

void WIFI::eventHandler(void* arg, esp_event_base_t event_base,
                        int32_t event_id, void* event_data) {
    WIFI* self = static_cast<WIFI*>(arg);

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        self->conectado = false;
        if (self->tentativasReconexao < MAX_TENTATIVAS) {
            esp_wifi_connect();
            self->tentativasReconexao++;
            ESP_LOGW(TAG, "Desconectado. Tentando reconectar (%d/%d)...",
                     self->tentativasReconexao, MAX_TENTATIVAS);
        } else {
            xEventGroupSetBits(self->wifiEventGroup, WIFI_FAIL_BIT);
            ESP_LOGE(TAG, "Falha ao conectar ao Wi-Fi apos %d tentativas.", MAX_TENTATIVAS);
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = static_cast<ip_event_got_ip_t*>(event_data);
        ESP_LOGI(TAG, "Conectado! IP obtido: " IPSTR, IP2STR(&event->ip_info.ip));
        self->tentativasReconexao = 0;
        self->conectado = true;
        xEventGroupSetBits(self->wifiEventGroup, WIFI_CONNECTED_BIT);
    }
}

void WIFI::inicializa() {
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    wifiEventGroup = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &WIFI::eventHandler, this, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &WIFI::eventHandler, this, &instance_got_ip));

    wifi_config_t wifi_config = {};
    std::strncpy(reinterpret_cast<char*>(wifi_config.sta.ssid),
                 ssid.c_str(), sizeof(wifi_config.sta.ssid) - 1);
    std::strncpy(reinterpret_cast<char*>(wifi_config.sta.password),
                 senha.c_str(), sizeof(wifi_config.sta.password) - 1);
    wifi_config.sta.threshold.authmode = senha.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG, "Conectando a rede '%s'...", ssid.c_str());

    EventBits_t bits = xEventGroupWaitBits(
        wifiEventGroup,
        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
        pdFALSE,
        pdFALSE,
        portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Conexao Wi-Fi estabelecida com sucesso.");
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGE(TAG, "Nao foi possivel conectar a rede '%s'.", ssid.c_str());
    }
}

bool WIFI::estaConectado() const {
    return conectado;
}
