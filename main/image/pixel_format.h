#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Formatos de saída do stream. */
typedef enum {
    PIXEL_RGB565 = 0,   /* 2 bytes/pixel, byte alto primeiro (big-endian) */
    PIXEL_RGB888 = 1,   /* 3 bytes/pixel, ordem R, G, B */
} pixel_format_t;

/* "rgb565" / "rgb888" (sem diferenciar maiúsculas). false se inválido. */
bool pixel_format_parse(const char *name, pixel_format_t *out);
const char *pixel_format_name(pixel_format_t f);   /* "RGB565" / "RGB888" */
size_t pixel_format_bpp(pixel_format_t f);
size_t pixel_frame_len(int w, int h, pixel_format_t f);

/* Converte npixels de RGB565 big-endian (src) para RGB888 R,G,B (dst, 3*npixels bytes).
 * Retorna o número de bytes escritos. Replica os bits altos nos baixos (branco = 255). */
size_t rgb565_to_rgb888(const uint8_t *src, uint8_t *dst, size_t npixels);
