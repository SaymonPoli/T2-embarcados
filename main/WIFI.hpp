#ifndef WIFI_HPP
#define WIFI_HPP

#include <string>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_event.h"

/**
 * @brief Classe para gerenciar a conexão Wi-Fi (modo Station) no ESP32.
 */
class WIFI {
private:
    std::string ssid;
    std::string senha;
    EventGroupHandle_t wifiEventGroup;
    int tentativasReconexao;
    bool conectado;

    static constexpr int WIFI_CONNECTED_BIT = BIT0;
    static constexpr int WIFI_FAIL_BIT      = BIT1;
    static constexpr int MAX_TENTATIVAS     = 10;

    static void eventHandler(void* arg, esp_event_base_t event_base,
                             int32_t event_id, void* event_data);
    void inicializa();

public:
    /**
     * @brief Construtor que inicializa o Wi-Fi em modo STA e aguarda obtenção de IP.
     * @param ssid Nome da rede Wi-Fi.
     * @param senha Senha da rede Wi-Fi.
     */
    WIFI(const char* ssid, const char* senha);

    /**
     * @brief Indica se o ESP32 está conectado à rede Wi-Fi com IP atribuído.
     * @return true se conectado, false caso contrário.
     */
    bool estaConectado() const;
};

#endif // WIFI_HPP
