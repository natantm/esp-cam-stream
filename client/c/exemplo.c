/* gcc exemplo.c espcam_client.c -o exemplo && ./exemplo 192.168.0.50 240 [porta] [rgb565|rgb888] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "espcam_client.h"

int main(int argc, char **argv)
{
    const char *host = argc > 1 ? argv[1] : "192.168.0.50";
    int size = argc > 2 ? atoi(argv[2]) : 240;
    int port = argc > 3 ? atoi(argv[3]) : 80;
    espcam_format_t fmt = (argc > 4 && !strcmp(argv[4], "rgb888")) ? ESPCAM_RGB888 : ESPCAM_RGB565;
    int w, h; size_t len;

    unsigned char *buf = espcam_capture(host, port, size, fmt, &w, &h, &len);
    if (!buf) { fprintf(stderr, "falha na captura\n"); return 1; }

    printf("frame %dx%d, %zu bytes, primeiros bytes = %02X %02X\n", w, h, len, buf[0], buf[1]);
    FILE *f = fopen(fmt == ESPCAM_RGB888 ? "frame.rgb888" : "frame.rgb565", "wb");
    if (f) { fwrite(buf, 1, len, f); fclose(f); }
    free(buf);
    return 0;
}
