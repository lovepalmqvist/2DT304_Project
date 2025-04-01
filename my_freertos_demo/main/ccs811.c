#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/i2c.h"
#include "ccs811.h"
#include "ring_buffer.h"
#include "i2c_helpers.h"

static const char *TAG = "CCS811";


#define CCS811_I2C_ADDR 0x5A

extern int g_co2;

int ccs811_init(void)
{
    esp_err_t ret;
    uint8_t buf[2];
    int retries = 5;  // Try 5 times

    while (retries--) {
        ESP_LOGI(TAG, "Checking sensor readiness...");
        vTaskDelay(pdMS_TO_TICKS(2000));  // Wait 2 seconds between retries

        buf[0] = 0x20;
        ret = i2c_write(CCS811_I2C_ADDR, buf, 1);
        if (ret != ESP_OK) continue;

        ret = i2c_read(CCS811_I2C_ADDR, buf, 1);
        if (ret == ESP_OK && buf[0] == 0x81) {
            ESP_LOGI(TAG, "Sensor is ready.");
            break;
        }
    }
    
    if (buf[0] != 0x81) {
        ESP_LOGE(TAG, "HW_ID mismatch! (got 0x%02X, expected 0x81)", buf[0]);
        return -1;
    }

    // Send APP_START (0xF4)
    buf[0] = 0xF4;
    ret = i2c_write(CCS811_I2C_ADDR, buf, 1);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed APP_START");
        return -1;
    }

    vTaskDelay(pdMS_TO_TICKS(200));

    buf[0] = 0x01; // MEAS_MODE
    buf[1] = 0x10; // constant power, 1 measurement per second
    ret = i2c_write(CCS811_I2C_ADDR, buf, 2);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed setting MEAS_MODE");
        return -1;
    }

    vTaskDelay(pdMS_TO_TICKS(100)); // Fixes issue with CCS811 not initializing properly when connected to other power sources than computer.
    ESP_LOGI(TAG, "CCS811 initialized successfully!");
    return 0;
}

int ccs811_read_values(int *eCO2, int *TVOC)
{
    esp_err_t ret;
    uint8_t buf[5];

    // Write register pointer => 0x02
    buf[0] = 0x02;
    ret = i2c_write(CCS811_I2C_ADDR, buf, 1);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed writing ALG_RESULT_DATA reg address");
        return 0;
    }

    ret = i2c_read(CCS811_I2C_ADDR, buf, 5);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed reading ALG_RESULT_DATA");
        return 0;
    }

    uint8_t status = buf[4];
    if (status & 0x01) {
        ESP_LOGW(TAG, "CCS811 error bit set");
        return 0;
    }

    *eCO2 = (buf[0] << 8) | buf[1];
    *TVOC = (buf[2] << 8) | buf[3];
    return 1;
}

void ccs811_task(void *pvParams)
{
    if (ccs811_init() < 0) {
        ESP_LOGE(TAG, "CCS811 init failed, aborting task");
        vTaskDelete(NULL);
        return;
    }

    while (1) {
        int co2, tvoc;
        if (ccs811_read_values(&co2, &tvoc)) {
            ESP_LOGI(TAG, "CCS811 => eCO2=%d ppm, TVOC=%d ppb", co2, tvoc);

            g_co2 = co2;
        } else {
            ESP_LOGW(TAG, "Data not ready or error bit set");
        }
        vTaskDelay(pdMS_TO_TICKS(1000)); // 1-second loop
    }
}
