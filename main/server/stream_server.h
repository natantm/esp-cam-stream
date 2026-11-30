#pragma once

#include "esp_err.h"

/* Sobe o servidor HTTP: "/" (viewer) e "/stream?size=..&format=.." (frames crus). */
esp_err_t stream_server_start(void);
