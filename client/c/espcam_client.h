#ifndef ESPCAM_CLIENT_H
#define ESPCAM_CLIENT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Captura UM frame RGB565 do servidor ESP32-CAM (endpoint /stream).
 *
 *   host   : IP ou hostname da placa (ex.: "192.168.0.50")
 *   port   : porta HTTP (normalmente 80)
 *   size   : 96, 240 ou 320 (360 e aceito como alias de 320)
 *   format : ESPCAM_RGB565 ou ESPCAM_RGB888
 *   width  : (saida, opcional/NULL) largura do frame
 *   height : (saida, opcional/NULL) altura do frame
 *   len    : (saida, opcional/NULL) tamanho do buffer em bytes (= width*height*2 ou *3)
 *
 * Retorno: vetor unsigned char[] alocado com malloc contendo o frame cru
 * linha a linha:
 *   ESPCAM_RGB565: 2 bytes/pixel, pixel = (buf[2*i] << 8) | buf[2*i+1]
 *   ESPCAM_RGB888: 3 bytes/pixel, ordem R, G, B
 * O chamador deve liberar com free(). Em erro retorna NULL.
 */
typedef enum {
    ESPCAM_RGB565 = 0,
    ESPCAM_RGB888 = 1
} espcam_format_t;

unsigned char *espcam_capture(const char *host, int port, int size,
                              espcam_format_t format, int *width, int *height, size_t *len);

#ifdef __cplusplus
}
#endif

#endif /* ESPCAM_CLIENT_H */
