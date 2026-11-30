#include "camera_ctrl.h"

#include "camera_pins.h"
#include "esp_heap_caps.h"

static const cam_preset_t PRESETS[] = {
    {  96, FRAMESIZE_96X96,   96,  96 },
    { 240, FRAMESIZE_240X240, 240, 240 },
    { 320, FRAMESIZE_320X320, 320, 320 },   /* aproximação nativa de 360x360 */
};
#define N_PRESETS (sizeof(PRESETS) / sizeof(PRESETS[0]))

const cam_preset_t *camera_find_preset(int size)
{
    if (size == 360) size = 320;
    for (size_t i = 0; i < N_PRESETS; i++) {
        if (PRESETS[i].size == size) return &PRESETS[i];
    }
    return NULL;
}

size_t camera_sensor_frame_len(const cam_preset_t *p)
{
    return (size_t)p->w * p->h * 2;
}

bool camera_psram_available(void)
{
    return heap_caps_get_total_size(MALLOC_CAP_SPIRAM) > 0;
}

bool camera_has_memory_for(const cam_preset_t *p)
{
    if (camera_psram_available()) return true;
    size_t largest = heap_caps_get_largest_free_block(MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
    return largest >= camera_sensor_frame_len(p) + 8192;
}

esp_err_t camera_start(const cam_preset_t *p)
{
    const bool psram = camera_psram_available();
    camera_config_t config = {
        .ledc_channel = LEDC_CHANNEL_0,
        .ledc_timer = LEDC_TIMER_0,
        .pin_d0 = Y2_GPIO_NUM,
        .pin_d1 = Y3_GPIO_NUM,
        .pin_d2 = Y4_GPIO_NUM,
        .pin_d3 = Y5_GPIO_NUM,
        .pin_d4 = Y6_GPIO_NUM,
        .pin_d5 = Y7_GPIO_NUM,
        .pin_d6 = Y8_GPIO_NUM,
        .pin_d7 = Y9_GPIO_NUM,
        .pin_xclk = XCLK_GPIO_NUM,
        .pin_pclk = PCLK_GPIO_NUM,
        .pin_vsync = VSYNC_GPIO_NUM,
        .pin_href = HREF_GPIO_NUM,
        .pin_sccb_sda = SIOD_GPIO_NUM,
        .pin_sccb_scl = SIOC_GPIO_NUM,
        .pin_pwdn = PWDN_GPIO_NUM,
        .pin_reset = RESET_GPIO_NUM,
        .xclk_freq_hz = 20000000,
        .pixel_format = PIXFORMAT_RGB565,   /* o OV2640 só entrega RGB565 */
        .frame_size = p->fsize,
        .jpeg_quality = 12,                 /* ignorado em RGB565 */
        .fb_count = psram ? 2 : 1,
        .fb_location = psram ? CAMERA_FB_IN_PSRAM : CAMERA_FB_IN_DRAM,
        .grab_mode = psram ? CAMERA_GRAB_LATEST : CAMERA_GRAB_WHEN_EMPTY,
    };
    return esp_camera_init(&config);
}

void camera_stop(void)
{
    esp_camera_deinit();
}
