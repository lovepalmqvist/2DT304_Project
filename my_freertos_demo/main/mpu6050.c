#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "mpu6050.h"
#include "i2c_helpers.h"
#include "ring_buffer.h"
#include "esp_err.h"
#include "nvs_helpers.h"

static const char *TAG = "MPU6050";

#define MPU6050_ADDR  0x68
#define PWR_MGMT_1    0x6B
#define SMPLRT_DIV    0x19
#define CONFIG_REG    0x1A
#define GYRO_CONFIG   0x1B
#define INT_ENABLE    0x38
#define ACCEL_XOUT_H  0x3B

float filtered_val = 0.0f;
float ALPHA = 0.8f;
float THRESHOLD = 1.1f; // g-units. ~1g at rest, tune per preference
bool in_step = false;

extern int step_count;


static esp_err_t mpu6050_writeByte(uint8_t reg, uint8_t data)
{
    uint8_t d[2] = { reg, data };
    return i2c_write(MPU6050_ADDR, d, 2);
}

static esp_err_t mpu6050_readBytes(uint8_t start_reg, uint8_t *buffer, size_t len)
{
    // Write the start register
    esp_err_t err = i2c_write(MPU6050_ADDR, &start_reg, 1);
    if (err != ESP_OK) return err;

    // Read 'len' bytes
    return i2c_read(MPU6050_ADDR, buffer, len);
}

esp_err_t mpu6050_init(void)
{
    esp_err_t err;

    // Wake up device
    err = mpu6050_writeByte(PWR_MGMT_1, 0x01); // set clock
    if (err != ESP_OK) return err;

    // Sample rate divider
    err = mpu6050_writeByte(SMPLRT_DIV, 0x07); 
    if (err != ESP_OK) return err;

    // Configuration
    err = mpu6050_writeByte(CONFIG_REG, 0x00); 
    if (err != ESP_OK) return err;

    // Gyro config
    err = mpu6050_writeByte(GYRO_CONFIG, 0x00);
    if (err != ESP_OK) return err;

    // Interrupt enable
    err = mpu6050_writeByte(INT_ENABLE, 0x01);
    if (err != ESP_OK) return err;

    vTaskDelay(pdMS_TO_TICKS(100));
    ESP_LOGI(TAG, "MPU6050 initialized");
    return ESP_OK;
}

int16_t mpu6050_read_raw(uint8_t highReg)
{
    // Reads 2 bytes (high, low)
    uint8_t data[2];
    esp_err_t err = mpu6050_readBytes(highReg, data, 2);
    if (err != ESP_OK)
    {
        return 0;
    }
    int16_t value = (data[0] << 8) | data[1];
    return value;
}

void mpu6050_task(void *pvParam)
{
    if (mpu6050_init() != ESP_OK)
    {
        ESP_LOGE(TAG, "MPU6050 init failed!");
        vTaskDelete(NULL);
        return;
    }

    step_count = load_bpm_from_nvs();
    ESP_LOGI(TAG, "Reading MPU6050 data & counting steps...");

    while (1)
    {
        int16_t acc_x = mpu6050_read_raw(ACCEL_XOUT_H);
        int16_t acc_y = mpu6050_read_raw(ACCEL_XOUT_H + 2);
        int16_t acc_z = mpu6050_read_raw(ACCEL_XOUT_H + 4);

        // Convert to g 
        float Ax = acc_x / 16384.0f;
        float Ay = acc_y / 16384.0f;
        float Az = acc_z / 16384.0f;

        // Filter
        float mag_g = sqrtf(Ax * Ax + Ay * Ay + Az * Az);
        filtered_val = ALPHA * filtered_val + (1.0f - ALPHA) * mag_g;

        // Dedect steps
        if ((filtered_val > THRESHOLD) && (!in_step))
        {
            step_count++;
            in_step = true;
            ESP_LOGI(TAG, "Step detected. count=%d", step_count);
        }
        else if (filtered_val < THRESHOLD)
        {
            in_step = false;
        }

        ESP_LOGI(TAG, "Steps=%d, Filtered=%.2f g, Ax=%.2f, Ay=%.2f, Az=%.2f",
                 step_count, filtered_val, Ax, Ay, Az);
        store_bpm_to_nvs(step_count);

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
