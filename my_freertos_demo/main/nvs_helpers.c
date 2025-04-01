#include "nvs_helpers.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"

static const char *TAG = "NVS_HELPERS";

int load_bpm_from_nvs(void)
{
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open("storage", NVS_READONLY, &my_handle);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "NVS open for read failed: %s", esp_err_to_name(err));
        return -1;
    }

    int steps = -1;
    uint32_t temp;
    err = nvs_get_u32(my_handle, "last_step", &temp);
    switch (err) {
        case ESP_OK:
            steps = (int)temp;
            ESP_LOGI(TAG, "Loaded steps from NVS: %d", steps);
            break;
        case ESP_ERR_NVS_NOT_FOUND:
            ESP_LOGI(TAG, "NVS: 'last_step' not found, first run?");
            break;
        default:
            ESP_LOGE(TAG, "Error reading 'last_step': %s", esp_err_to_name(err));
            break;
    }

    nvs_close(my_handle);
    return steps;
}

void store_bpm_to_nvs(int steps)
{
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open("storage", NVS_READWRITE, &my_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS open for write failed: %s", esp_err_to_name(err));
        return;
    }

    err = nvs_set_u32(my_handle, "last_step", (uint32_t)steps);
    if (err == ESP_OK) {
        err = nvs_commit(my_handle);
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Error writing 'last_step': %s", esp_err_to_name(err));
    } else {
        ESP_LOGI(TAG, "Steps %d saved to NVS", steps);
    }

    nvs_close(my_handle);
}
