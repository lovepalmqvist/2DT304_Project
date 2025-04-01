#include "thingspeak.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include "ring_buffer.h"
#include "driver/adc.h"

extern int g_heartRate;
extern int g_co2;
extern int step_count;

extern bool is_wifi_connected(void);

#define THINGSPEAK_API_KEY "0RIKXPW4MVVJHFEW"
#define THINGSPEAK_URL     "http://api.thingspeak.com/update"

static const char *TAG = "ThingSpeak";

static bool do_thingspeak_post_old(int co2, int bpm, int steps, const char *timestamp);
static void flush_buffered_data(void);

void thingspeak_task(void *pvParam)
{
    // Wait a bit for Wi-Fi or initialization, makes it so that empty data isn't being sent.
    vTaskDelay(pdMS_TO_TICKS(10000));

    while (1)
    {
        // Build new reading
        int heartRate = g_heartRate;
        int co2Val    = g_co2;
        int stepsVal  = step_count;

        time_t now = time(NULL);
        struct tm timeinfo;
        localtime_r(&now, &timeinfo);

        char datetime_str[32];
        strftime(datetime_str, sizeof(datetime_str), "%Y-%m-%d_%H:%M:%S", &timeinfo);

        // Prepare the query
        char query[128];
        snprintf(query, sizeof(query),
                 "api_key=%s&field1=%d&field2=%d&field3=%d",
                 THINGSPEAK_API_KEY, heartRate, co2Val, stepsVal);

        // Setup POST
        esp_http_client_config_t config = {
            .url = THINGSPEAK_URL,
            .method = HTTP_METHOD_POST,
            .timeout_ms = 10000 
        };
        esp_http_client_handle_t client = esp_http_client_init(&config);
        if (!client) {
            ESP_LOGE(TAG, "HTTP client init failed");
        } else {
            esp_http_client_set_header(client, "Content-Type", "application/x-www-form-urlencoded");
            esp_http_client_set_post_field(client, query, strlen(query));

            // Perform request
            esp_err_t err = esp_http_client_perform(client);
            if (err == ESP_OK) {
                int status = esp_http_client_get_status_code(client);
                ESP_LOGI(TAG, "ThingSpeak POST status = %d", status);

                // If not 2xx treat as fail, store in ring buffer
                if (status < 200 || status >= 300) {
                    ESP_LOGW(TAG, "Server responded with %d, storing in buffer", status);
                    add_record(co2Val, heartRate, stepsVal, datetime_str);
                }
            } else {
                ESP_LOGE(TAG, "HTTP POST request failed: %s -> storing in buffer", esp_err_to_name(err));
                add_record(co2Val, heartRate, stepsVal, datetime_str);
            }

            esp_http_client_cleanup(client);
        }

        vTaskDelay(pdMS_TO_TICKS(15000));

        // Attempt to flush older data
        flush_buffered_data();

    }
}

static void flush_buffered_data(void)
{
    int count = get_record_count();
    if (count > 0) {
        ESP_LOGI(TAG, "Flushing %d old records...", count);
    } else {
        ESP_LOGI(TAG, "No old records to flush");
    }

    while (true) {
        sensor_record_t rec;
        if (!peek_record(&rec)) {
            ESP_LOGI(TAG, "No more old records in buffer");
            break; 
        }

        ESP_LOGI(TAG, "Attempting old record: co2=%d, bpm=%d, steps=%d, ts=%s",
                 rec.co2, rec.bpm, rec.steps, rec.timestamp);

        bool ok = do_thingspeak_post_old(rec.co2, rec.bpm, rec.steps, rec.timestamp);
        if (ok) {
            remove_oldest_record();
            ESP_LOGI(TAG, "Old record sent OK => wait 15s for next");
            vTaskDelay(pdMS_TO_TICKS(15000));
        } else {
            ESP_LOGW(TAG, "Fail sending old record => stop flush");
            break;
        }
    }
}

static bool do_thingspeak_post_old(int co2, int bpm, int steps, const char *timestamp)
{
    // Build query with field4=timestamp
    char query[128];
    snprintf(query, sizeof(query),
             "api_key=%s&field1=%d&field2=%d&field3=%d&field4=%s",
             THINGSPEAK_API_KEY, bpm, co2, steps, timestamp);

    ESP_LOGI(TAG, "Re-sending old record: %s", query);

    esp_http_client_config_t config = {
        .url = THINGSPEAK_URL,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 10000
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        ESP_LOGE(TAG, "HTTP client init failed in do_thingspeak_post_old");
        return false;
    }

    esp_http_client_set_header(client, "Content-Type", "application/x-www-form-urlencoded");
    esp_http_client_set_post_field(client, query, strlen(query));

    esp_err_t err = esp_http_client_perform(client);
    ESP_LOGI(TAG, "esp_http_client_perform returned %s", esp_err_to_name(err));

    bool success = false;
    if (err == ESP_OK) {
        int status_code = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "Old record POST status code: %d", status_code);
        if (status_code >= 200 && status_code < 300) {
            success = true;
        } else {
            ESP_LOGW(TAG, "Server responded %d for old record", status_code);
        }
    } else {
        ESP_LOGE(TAG, "Sending old record failed: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return success;
}
