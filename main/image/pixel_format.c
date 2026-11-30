#include "pixel_format.h"

#include <strings.h>

bool pixel_format_parse(const char *name, pixel_format_t *out)
{
    if (!strcasecmp(name, "rgb565")) { *out = PIXEL_RGB565; return true; }
    if (!strcasecmp(name, "rgb888")) { *out = PIXEL_RGB888; return true; }
    return false;
}

const char *pixel_format_name(pixel_format_t f)
{
    return f == PIXEL_RGB888 ? "RGB888" : "RGB565";
}

size_t pixel_format_bpp(pixel_format_t f)
{
    return f == PIXEL_RGB888 ? 3 : 2;
}

size_t pixel_frame_len(int w, int h, pixel_format_t f)
{
    return (size_t)w * (size_t)h * pixel_format_bpp(f);
}

size_t rgb565_to_rgb888(const uint8_t *src, uint8_t *dst, size_t npixels)
{
    uint8_t *d = dst;
    for (size_t i = 0; i < npixels; i++) {
        uint16_t px = ((uint16_t)src[0] << 8) | src[1];
        uint8_t r = (uint8_t)((px >> 11) << 3);
        uint8_t g = (uint8_t)(((px >> 5) & 0x3F) << 2);
        uint8_t b = (uint8_t)((px & 0x1F) << 3);
        *d++ = r | (r >> 5);
        *d++ = g | (g >> 6);
        *d++ = b | (b >> 5);
        src += 2;
    }
    return (size_t)(d - dst);
}
