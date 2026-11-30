#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_camera.h"
#include "esp_err.h"

/* Resolução quadrada nativa do driver (sem escalonamento por software). */
typedef struct {
    int         size;       /* valor aceito em ?size= */
    framesize_t fsize;
    uint16_t    w, h;
} cam_preset_t;

/* Procura o preset por tamanho (96, 240, 320; 360 é alias de 320). NULL se não existir. */
const cam_preset_t *camera_find_preset(int size);

/* Bytes de um frame RGB565 do sensor nesse preset. */
size_t camera_sensor_frame_len(const cam_preset_t *p);

/* true se há PSRAM disponível para os frame buffers. */
bool camera_psram_available(void);

/* Sem PSRAM, confere se o frame cabe num bloco contíguo de DRAM. */
bool camera_has_memory_for(const cam_preset_t *p);

/* Inicializa a câmera em RGB565 para o preset (reinit a cada troca de resolução). */
esp_err_t camera_start(const cam_preset_t *p);
void camera_stop(void);
