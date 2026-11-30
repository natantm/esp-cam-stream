#include "stream_server.h"

#include <stdio.h>
#include <stdlib.h>

#include "camera_ctrl.h"
#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "pixel_format.h"
#include "viewer_page.h"

#define TAG "STREAM"
#define ROWS_PER_CHUNK 8   /* linhas RGB888 por chunk HTTP */

static esp_err_t bad_request(httpd_req_t *req, const char *msg)
{
    httpd_resp_set_status(req, "400 Bad Request");
    return httpd_resp_sendstr(req, msg);
}

static esp_err_t unavailable(httpd_req_t *req, const char *msg)
{
    httpd_resp_set_status(req, "503 Service Unavailable");
    return httpd_resp_sendstr(req, msg);
}

static esp_err_t index_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, VIEWER_PAGE_HTML, HTTPD_RESP_USE_STRLEN);
}

/* Envia um frame RGB565 da câmera no formato pedido. */
static esp_err_t send_frame(httpd_req_t *req, const camera_fb_t *fb, const cam_preset_t *p,
                            pixel_format_t fmt, uint8_t *rowbuf)
{
    if (fmt == PIXEL_RGB565) {
        return httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
    }
    const uint8_t *src = fb->buf;
    for (int y = 0; y < p->h; y += ROWS_PER_CHUNK) {
        int rows = (p->h - y < ROWS_PER_CHUNK) ? p->h - y : ROWS_PER_CHUNK;
        size_t n = rgb565_to_rgb888(src, rowbuf, (size_t)rows * p->w);
        src += (size_t)rows * p->w * 2;
        esp_err_t res = httpd_resp_send_chunk(req, (const char *)rowbuf, n);
        if (res != ESP_OK) return res;
    }
    return ESP_OK;
}

/*
 * GET /stream?size=96|240|320[&format=rgb565|rgb888]
 *   (360 é alias de 320; format padrão = rgb565)
 *
 * Resposta: HTTP chunked, application/octet-stream, cabeçalhos X-Width / X-Height /
 * X-Pixel-Format. Corpo = frames crus contíguos de largura*altura*bpp bytes, sem
 * delimitadores (as fronteiras dos chunks HTTP não têm significado).
 */
static esp_err_t stream_handler(httpd_req_t *req)
{
    int size = 240;
    pixel_format_t fmt = PIXEL_RGB565;
    char query[64], val[12];

    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        if (httpd_query_key_value(query, "size", val, sizeof(val)) == ESP_OK) {
            size = atoi(val);
        }
        if (httpd_query_key_value(query, "format", val, sizeof(val)) == ESP_OK &&
            !pixel_format_parse(val, &fmt)) {
            return bad_request(req, "format deve ser rgb565 ou rgb888");
        }
    }

    const cam_preset_t *p = camera_find_preset(size);
    if (!p) return bad_request(req, "size deve ser 96, 240 ou 320");

    const size_t cam_len = camera_sensor_frame_len(p);
    const size_t frame_len = pixel_frame_len(p->w, p->h, fmt);

    if (!camera_has_memory_for(p)) {
        ESP_LOGE(TAG, "Sem memória p/ %ux%u", p->w, p->h);
        return unavailable(req, "memoria insuficiente para essa resolucao (habilite PSRAM)");
    }

    esp_err_t err = camera_start(p);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init falhou: 0x%x", err);
        httpd_resp_set_status(req, "500 Internal Server Error");
        return httpd_resp_sendstr(req, "falha ao iniciar a camera");
    }

    uint8_t *rowbuf = NULL;
    if (fmt == PIXEL_RGB888) {
        rowbuf = heap_caps_malloc((size_t)p->w * 3 * ROWS_PER_CHUNK, MALLOC_CAP_8BIT);
        if (!rowbuf) {
            camera_stop();
            return unavailable(req, "sem memoria para conversao");
        }
    }

    char hw[8], hh[8];
    snprintf(hw, sizeof(hw), "%u", p->w);
    snprintf(hh, sizeof(hh), "%u", p->h);
    httpd_resp_set_type(req, "application/octet-stream");
    httpd_resp_set_hdr(req, "X-Width", hw);
    httpd_resp_set_hdr(req, "X-Height", hh);
    httpd_resp_set_hdr(req, "X-Pixel-Format", pixel_format_name(fmt));
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");

    ESP_LOGI(TAG, "Streaming %ux%u %s (%u bytes/frame)", p->w, p->h,
             pixel_format_name(fmt), (unsigned)frame_len);

    esp_err_t res = ESP_OK;
    while (res == ESP_OK) {
        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) {
            ESP_LOGE(TAG, "Camera capture failed");
            break;
        }
        if (fb->format != PIXFORMAT_RGB565 || fb->len != cam_len) {
            ESP_LOGE(TAG, "Frame inesperado: fmt=%d len=%u", fb->format, (unsigned)fb->len);
            res = ESP_FAIL;
        } else {
            res = send_frame(req, fb, p, fmt, rowbuf);
        }
        esp_camera_fb_return(fb);
    }

    free(rowbuf);
    camera_stop();
    return res;
}

esp_err_t stream_server_start(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;

    httpd_handle_t server = NULL;
    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK) return err;

    httpd_uri_t index_uri  = { .uri = "/",       .method = HTTP_GET, .handler = index_handler,  .user_ctx = NULL };
    httpd_uri_t stream_uri = { .uri = "/stream", .method = HTTP_GET, .handler = stream_handler, .user_ctx = NULL };
    httpd_register_uri_handler(server, &index_uri);
    httpd_register_uri_handler(server, &stream_uri);
    return ESP_OK;
}
