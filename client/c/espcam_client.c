/* Cliente C (POSIX sockets, sem dependencias) para o stream RGB565 do ESP32-CAM. */
#include "espcam_client.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netdb.h>

#define TIMEOUT_S 10

/* ---- leitura bufferizada simples sobre o socket ---- */
typedef struct {
    int fd;
    unsigned char buf[2048];
    size_t pos, end;
} rd_t;

static int rd_byte(rd_t *r)
{
    if (r->pos == r->end) {
        ssize_t n = recv(r->fd, r->buf, sizeof(r->buf), 0);
        if (n <= 0) return -1;
        r->pos = 0;
        r->end = (size_t)n;
    }
    return r->buf[r->pos++];
}

static int rd_exact(rd_t *r, unsigned char *dst, size_t n)
{
    while (n) {
        if (r->pos == r->end) {
            if (n >= sizeof(r->buf)) {          /* le direto no destino */
                ssize_t k = recv(r->fd, dst, n, 0);
                if (k <= 0) return -1;
                dst += k; n -= (size_t)k;
                continue;
            }
            int c = rd_byte(r);
            if (c < 0) return -1;
            *dst++ = (unsigned char)c; n--;
            continue;
        }
        size_t k = r->end - r->pos;
        if (k > n) k = n;
        memcpy(dst, r->buf + r->pos, k);
        r->pos += k; dst += k; n -= k;
    }
    return 0;
}

/* le uma linha terminada em \n (remove \r\n). Retorna tamanho ou -1. */
static int rd_line(rd_t *r, char *out, size_t max)
{
    size_t i = 0;
    for (;;) {
        int c = rd_byte(r);
        if (c < 0) return -1;
        if (c == '\n') break;
        if (c != '\r' && i + 1 < max) out[i++] = (char)c;
    }
    out[i] = 0;
    return (int)i;
}

static int connect_to(const char *host, int port)
{
    char ps[16];
    snprintf(ps, sizeof(ps), "%d", port);
    struct addrinfo hints = {0}, *res = NULL, *a;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, ps, &hints, &res) != 0) return -1;

    int fd = -1;
    for (a = res; a; a = a->ai_next) {
        fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (fd < 0) continue;
        struct timeval tv = { TIMEOUT_S, 0 };
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
        if (connect(fd, a->ai_addr, a->ai_addrlen) == 0) break;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    return fd;
}

unsigned char *espcam_capture(const char *host, int port, int size,
                              espcam_format_t format, int *width, int *height, size_t *len)
{
    unsigned char *frame = NULL;
    int fd = connect_to(host, port);
    if (fd < 0) return NULL;

    char req[256];
    int n = snprintf(req, sizeof(req),
                     "GET /stream?size=%d&format=%s HTTP/1.1\r\nHost: %s\r\n"
                     "Connection: close\r\n\r\n", size,
                     format == ESPCAM_RGB888 ? "rgb888" : "rgb565", host);
    if (send(fd, req, (size_t)n, 0) != n) goto fail;

    rd_t r = { .fd = fd };
    char line[256];

    /* status */
    if (rd_line(&r, line, sizeof(line)) < 0 || !strstr(line, " 200")) goto fail;

    /* cabecalhos */
    int w = 0, h = 0, chunked = 0;
    for (;;) {
        int k = rd_line(&r, line, sizeof(line));
        if (k < 0) goto fail;
        if (k == 0) break;
        if (!strncasecmp(line, "X-Width:", 8)) w = atoi(line + 8);
        else if (!strncasecmp(line, "X-Height:", 9)) h = atoi(line + 9);
        else if (!strncasecmp(line, "Transfer-Encoding:", 18) && strcasestr(line, "chunked")) chunked = 1;
    }
    if (w <= 0 || h <= 0) goto fail;

    size_t flen = (size_t)w * (size_t)h * (format == ESPCAM_RGB888 ? 3 : 2);
    frame = malloc(flen);
    if (!frame) goto fail;

    /* corpo: junta bytes (decodificando chunked) ate completar um frame */
    size_t got = 0;
    while (got < flen) {
        size_t chunk;
        if (chunked) {
            if (rd_line(&r, line, sizeof(line)) < 0) goto fail;
            chunk = strtoul(line, NULL, 16);
            if (chunk == 0) goto fail;
        } else {
            chunk = flen - got;
        }
        size_t take = chunk < flen - got ? chunk : flen - got;
        if (rd_exact(&r, frame + got, take) < 0) goto fail;
        got += take;
        /* RGB888 chega em varios chunks por frame; consome o CRLF apos cada chunk */
        if (take == chunk && chunked && rd_line(&r, line, sizeof(line)) < 0) goto fail;
    }

    close(fd);
    if (width)  *width  = w;
    if (height) *height = h;
    if (len)    *len    = flen;
    return frame;

fail:
    free(frame);
    close(fd);
    return NULL;
}
