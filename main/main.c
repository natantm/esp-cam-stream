#include "esp_log.h"
#include "nvs_flash.h"
#include "server/stream_server.h"
#include "wifi/wifi_sta.h"

#define TAG "ESP_CAM"

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(wifi_sta_start());

    /* A câmera é iniciada sob demanda em /stream (a resolução depende do pedido). */
    ESP_ERROR_CHECK(stream_server_start());
    ESP_LOGI(TAG, "Camera Stream Ready!");
}
