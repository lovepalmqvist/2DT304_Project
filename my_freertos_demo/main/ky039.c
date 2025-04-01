#include "ky039.h"
#include "esp_log.h"
#include "driver/adc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <math.h>
#include "ring_buffer.h"

static const char *TAG = "KY039";

static uint32_t max_value = 0;
static bool is_peak = false;

#define SAMPLE_DELAY_MS  60
#define WINDOW_DURATION_MS 10000
#define KY039_ADC_CHANNEL ADC1_CHANNEL_4

extern int g_heartRate;

static bool heartbeat_detected(uint32_t scaled_adc, int delay_msec)
{
    static bool result = false;
    result = false;

    scaled_adc = (scaled_adc * 1000) / delay_msec;

    if (scaled_adc * 4 < max_value) {
        max_value = (uint32_t)(scaled_adc * 0.8f);
    }

    uint32_t threshold = 1000 / delay_msec;
    if (scaled_adc > max_value - threshold) {
        if (scaled_adc > max_value) {
            max_value = scaled_adc;
        }
        if (!is_peak) {
            result = true;
        }
        is_peak = true;
    } else if (scaled_adc < max_value - (3000 / delay_msec)) {
        is_peak = false;
        max_value -= (1000 / delay_msec);
    }

    return result;
}

void ky039_task(void *pvParameters)
{
    ESP_LOGI(TAG, "KY-039 heart rate measurement task started.");

    adc1_config_width(ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(KY039_ADC_CHANNEL, ADC_ATTEN_DB_0);

    while (1) {
        // 1) Start a new 10-second window
        int beat_count = 0;
        int elapsed_ms = 0;

        // 2) Collect data for 10 seconds
        while (elapsed_ms < WINDOW_DURATION_MS) {
            int raw_adc = adc1_get_raw(KY039_ADC_CHANNEL);
            if (raw_adc < 0) {
                ESP_LOGW(TAG, "ADC read error (raw=%d)", raw_adc);
                raw_adc = 0;
            }

            // Scale to ~16-bit
            uint32_t scaled = (uint32_t)raw_adc << 4;

            // Check for heartbeat
            if (heartbeat_detected(scaled, SAMPLE_DELAY_MS)) {
                beat_count++;
            }

            vTaskDelay(pdMS_TO_TICKS(SAMPLE_DELAY_MS));
            elapsed_ms += SAMPLE_DELAY_MS;
        }

        // 3) BPM = beat_count * 6
        int bpm = beat_count * 6;
        ESP_LOGI(TAG, "10s window: %d beats => %d BPM", beat_count, bpm);

        g_heartRate = bpm;
    }
}
