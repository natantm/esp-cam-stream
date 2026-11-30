#pragma once

#include "esp_err.h"

/* Conecta em modo STA usando WIFI_SSID / WIFI_PASS (main/wifi_env.h).
 * Bloqueia até obter IP (logado na serial). Reconecta sozinho se cair. */
esp_err_t wifi_sta_start(void);
