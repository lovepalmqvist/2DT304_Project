#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "driver/adc.h"
#include "esp_system.h"
#include "esp_log.h"

// =====================
//  MPU6050 Registers
// =====================
#define MPU6050_ADDR 0x68 // (0x68 if AD0=GND, or 0x69 if AD0=VCC)
#define PWR_MGMT_1 0x6B
#define SMPLRT_DIV 0x19
#define CONFIG_REG 0x1A
#define GYRO_CONFIG 0x1B
#define INT_ENABLE 0x38
#define ACCEL_XOUT_H 0x3B
// (ACCEL_YOUT_H = 0x3D, ACCEL_ZOUT_H = 0x3F, etc.)

// =======================
// Configuration
// =======================
#define I2C_MASTER_NUM I2C_NUM_0  // or I2C_NUM_1
#define I2C_MASTER_SDA_IO 21      // GPIO21 for SDA
#define I2C_MASTER_SCL_IO 22      // GPIO22 for SCL
#define I2C_MASTER_FREQ_HZ 100000 // 100kHz
#define CCS811_I2C_ADDR 0x5A      // Sometimes 0x5A, depends on module

static const char *TAG = "my_app";

// =====================
//  Step Detection Params
// =====================
static float filtered_val = 0.0f; // Low-pass filter accumulator
static float ALPHA = 0.8f;        // Filter factor (0..1). Higher => smoother
static float THRESHOLD = 1.1f;    // g-units. ~1g at rest, tune per your preference

static int step_count = 0;
static bool in_step = false;

#define KY039_ADC_CHANNEL ADC2_CHANNEL_2 // GPIO4 => ADC2_CHANNEL_0
#define SAMPLE_DELAY_MS 60              // from Python code "delay_msec = 60"
#define WINDOW_DURATION_MS 10000         // 10 seconds

static uint32_t max_value = 0;
static bool is_peak = false;

// -------------------------------------------------------
// 1) Initialize I2C driver
// -------------------------------------------------------
static void i2c_master_init(void)
{
  i2c_config_t conf = {
      .mode = I2C_MODE_MASTER,
      .sda_io_num = I2C_MASTER_SDA_IO,
      .scl_io_num = I2C_MASTER_SCL_IO,
      .sda_pullup_en = GPIO_PULLUP_ENABLE,
      .scl_pullup_en = GPIO_PULLUP_ENABLE,
      .master.clk_speed = I2C_MASTER_FREQ_HZ,
  };
  ESP_ERROR_CHECK(i2c_param_config(I2C_MASTER_NUM, &conf));
  ESP_ERROR_CHECK(i2c_driver_install(I2C_MASTER_NUM, I2C_MODE_MASTER, 0, 0, 0));
}

// -------------------------------------------------------
// 2) Simple helpers to write/read via I2C
// -------------------------------------------------------
static esp_err_t i2c_write(uint8_t devAddr, const uint8_t *data, size_t len)
{
  return i2c_master_write_to_device(I2C_MASTER_NUM, devAddr, data, len,
                                    pdMS_TO_TICKS(1000));
}

static esp_err_t i2c_read(uint8_t devAddr, uint8_t *data, size_t len)
{
  return i2c_master_read_from_device(I2C_MASTER_NUM, devAddr, data, len,
                                     pdMS_TO_TICKS(1000));
}

// -------------------------------------------------------
// 3) CCS811 init: verify HW_ID = 0x81, start app, set MEAS_MODE
// -------------------------------------------------------
static int ccs811_init(void)
{
  esp_err_t ret;
  uint8_t buf[2];

  // Read HW_ID register (0x20). Should be 0x81 if correct CCS811
  buf[0] = 0x20;
  ret = i2c_write(CCS811_I2C_ADDR, buf, 1);
  if (ret != ESP_OK)
  {
    ESP_LOGE(TAG, "Failed to write HW_ID reg address");
    return -1;
  }

  ret = i2c_read(CCS811_I2C_ADDR, buf, 1);
  if (ret != ESP_OK)
  {
    ESP_LOGE(TAG, "Failed to read HW_ID");
    return -1;
  }
  if (buf[0] != 0x81)
  {
    ESP_LOGE(TAG, "HW_ID mismatch! (got 0x%02X, expected 0x81)", buf[0]);
    return -1;
  }

  // Send APP_START (0xF4)
  buf[0] = 0xF4;
  ret = i2c_write(CCS811_I2C_ADDR, buf, 1);
  if (ret != ESP_OK)
  {
    ESP_LOGE(TAG, "Failed APP_START");
    return -1;
  }

  // Set MEAS_MODE register (0x01) to 0x10 => 1-second continuous measurement
  buf[0] = 0x01; // MEAS_MODE
  buf[1] = 0x10; // constant power, 1 measurement per second
  ret = i2c_write(CCS811_I2C_ADDR, buf, 2);
  if (ret != ESP_OK)
  {
    ESP_LOGE(TAG, "Failed setting MEAS_MODE");
    return -1;
  }

  vTaskDelay(pdMS_TO_TICKS(100)); // Let it settle
  ESP_LOGI(TAG, "CCS811 initialized successfully!");
  return 0;
}

// -------------------------------------------------------
// 4) Read eCO2/TVOC from ALG_RESULT_DATA (0x02)
// -------------------------------------------------------
static int ccs811_read_values(int *eCO2, int *TVOC)
{
  esp_err_t ret;
  uint8_t buf[5];

  // Write register pointer => 0x02
  buf[0] = 0x02;
  ret = i2c_write(CCS811_I2C_ADDR, buf, 1);
  if (ret != ESP_OK)
  {
    ESP_LOGE(TAG, "Failed writing ALG_RESULT_DATA reg address");
    return 0; // fail
  }

  // Read 5 bytes: eCO2(2), TVOC(2), Status(1)
  ret = i2c_read(CCS811_I2C_ADDR, buf, 5);
  if (ret != ESP_OK)
  {
    ESP_LOGE(TAG, "Failed reading ALG_RESULT_DATA");
    return 0; // fail
  }

  // byte4 has status/error bits
  uint8_t status = buf[4];
  if (status & 0x01)
  {
    ESP_LOGW(TAG, "CCS811 error bit set");
    return 0;
  }

  *eCO2 = (buf[0] << 8) | buf[1];
  *TVOC = (buf[2] << 8) | buf[3];
  return 1; // success
}

static esp_err_t mpu6050_writeByte(uint8_t reg, uint8_t data)
{
  uint8_t d[2];
  d[0] = reg;
  d[1] = data;
  return i2c_master_write_to_device(I2C_MASTER_NUM, MPU6050_ADDR,
                                    d, 2, pdMS_TO_TICKS(1000));
}

// Read multiple bytes starting from a register
static esp_err_t mpu6050_readBytes(uint8_t start_reg, uint8_t *buffer, size_t len)
{
  esp_err_t err;
  // Write the start register
  err = i2c_master_write_to_device(I2C_MASTER_NUM, MPU6050_ADDR,
                                   &start_reg, 1,
                                   pdMS_TO_TICKS(1000));
  if (err != ESP_OK)
    return err;

  // Read 'len' bytes
  err = i2c_master_read_from_device(I2C_MASTER_NUM, MPU6050_ADDR,
                                    buffer, len,
                                    pdMS_TO_TICKS(1000));
  return err;
}

// =====================
//  MPU6050 Init
// =====================
static esp_err_t mpu6050_init(void)
{
  esp_err_t err;

  // 1) Wake up (PWR_MGMT_1) => 0x00 or 0x01
  err = mpu6050_writeByte(PWR_MGMT_1, 0x01);
  if (err != ESP_OK)
    return err;

  // 2) Sample rate divider (SMPLRT_DIV) => 7 => 1kHz/(7+1)=125Hz
  err = mpu6050_writeByte(SMPLRT_DIV, 0x07);
  if (err != ESP_OK)
    return err;

  // 3) Configuration register (CONFIG_REG) => 0
  err = mpu6050_writeByte(CONFIG_REG, 0x00);
  if (err != ESP_OK)
    return err;

  // 4) Gyro config (GYRO_CONFIG) => 0x18 => ±2000 deg/s
  //    or 0x08 => ±500 deg/s, 0x00 => ±250 deg/s
  err = mpu6050_writeByte(GYRO_CONFIG, 0x00); // ±250 deg/s = 0x00
  if (err != ESP_OK)
    return err;

  // 5) Interrupt enable (INT_ENABLE) => 1
  err = mpu6050_writeByte(INT_ENABLE, 0x01);
  if (err != ESP_OK)
    return err;

  // small delay
  vTaskDelay(pdMS_TO_TICKS(100));
  ESP_LOGI(TAG, "MPU6050 initialized");
  return ESP_OK;
}

// ============================
//  Read raw 16-bit from a reg
// ============================
static int16_t mpu6050_read_raw(uint8_t highReg)
{
  // highReg = ACCEL_XOUT_H, etc.
  // We'll read 2 bytes: (high, low)
  // Return combined int16_t
  esp_err_t err;
  uint8_t data[2];
  err = mpu6050_readBytes(highReg, data, 2);
  if (err != ESP_OK)
  {
    // error => return 0
    return 0;
  }
  int16_t value = (data[0] << 8) | data[1];
  return value;
}

// ============================
//  Step Counting Task
// ============================
void mpu6050_task(void *pvParam)
{
  // Initialize device
  if (mpu6050_init() != ESP_OK)
  {
    ESP_LOGE(TAG, "MPU6050 init failed!");
    vTaskDelete(NULL);
    return;
  }

  ESP_LOGI(TAG, "Reading MPU6050 data & counting steps...");

  while (1)
  {
    // ---------------------------
    // 1) Read accelerometer raw
    // ---------------------------
    int16_t acc_x = mpu6050_read_raw(ACCEL_XOUT_H);
    int16_t acc_y = mpu6050_read_raw(ACCEL_XOUT_H + 2);
    int16_t acc_z = mpu6050_read_raw(ACCEL_XOUT_H + 4);

    // Convert raw to 'g' (±2g => 16384 LSB/g)
    // If you changed the config to ±4g / ±8g, the LSB scale differs
    float Ax = acc_x / 16384.0f;
    float Ay = acc_y / 16384.0f;
    float Az = acc_z / 16384.0f;

    // ---------------------------
    // 2) Compute magnitude & filter
    // ---------------------------
    float mag_g = sqrtf(Ax * Ax + Ay * Ay + Az * Az);

    // Low-pass filter
    filtered_val = ALPHA * filtered_val + (1.0f - ALPHA) * mag_g;

    // ---------------------------
    // 3) Simple peak detection
    // ---------------------------
    if ((filtered_val > THRESHOLD) && (!in_step))
    {
      step_count++;
      in_step = true;
    }
    else if (filtered_val < THRESHOLD)
    {
      in_step = false;
    }

    // ---------------------------
    // 4) Print info
    // ---------------------------
    ESP_LOGI(TAG, "Steps=%d, Filtered=%.2f g, Ax=%.2f, Ay=%.2f, Az=%.2f",
             step_count, filtered_val, Ax, Ay, Az);

    // ~10Hz sampling => 100ms
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

// --------------------------------------------------------------------------------
static bool heartbeat_detected(uint32_t scaled_adc, int delay_msec)
{
  static bool result = false;
  result = false;

  // Scale according to sampling interval (like your Python code)
  scaled_adc = (scaled_adc * 1000) / delay_msec;

  // If raw_value*4 < max_value => reduce max_value
  if (scaled_adc * 4 < max_value)
  {
    max_value = (uint32_t)(scaled_adc * 0.8f);
  }

  // Peak detection logic
  uint32_t threshold = 1000 / delay_msec;
  if (scaled_adc > max_value - threshold)
  {
    if (scaled_adc > max_value)
    {
      max_value = scaled_adc;
    }
    // Assign one heartbeat to the detected peak
    if (!is_peak)
    {
      result = true;
    }
    is_peak = true;
  }
  else if (scaled_adc < max_value - (3000 / delay_msec))
  {
    is_peak = false;
    max_value -= (1000 / delay_msec);
  }

  return result;
}

// --------------------------------------------------------------------------
// The FreeRTOS task – measures beats over 10-second windows
// --------------------------------------------------------------------------
void ky039_task(void *pvParameters)
{
  ESP_LOGI(TAG, "KY-039 10-second window heart rate measurement started.");

  // Configure ADC2 for GPIO2, 12-bit, 0 dB attenuation
  adc2_config_channel_atten(KY039_ADC_CHANNEL, ADC_ATTEN_DB_0);

  while (1)
  {
    // 1) Start a new 10-second window
    int beat_count = 0;
    int elapsed_ms = 0;

    // 2) Collect data for 10 seconds
    while (elapsed_ms < WINDOW_DURATION_MS)
    {
      // (a) Read raw ADC (12-bit => 0..4095)
      int raw_adc = 0;
      esp_err_t ret = adc2_get_raw(KY039_ADC_CHANNEL, ADC_WIDTH_BIT_12, &raw_adc);
      if (ret != ESP_OK)
      {
        ESP_LOGW(TAG, "ADC read error %d", ret);
        raw_adc = 0;
      }

      // (b) Scale to ~16-bit range (0..65520)
      uint32_t scaled = (uint32_t)raw_adc << 4;

      // (c) Check if a new heartbeat peak is detected
      if (heartbeat_detected(scaled, SAMPLE_DELAY_MS))
      {
        beat_count++;
      }

      // (d) Wait 60 ms, increment elapsed time
      vTaskDelay(pdMS_TO_TICKS(SAMPLE_DELAY_MS));
      elapsed_ms += SAMPLE_DELAY_MS;
    }

    // 3) After 10 seconds, compute BPM
    // BPM = beats in 10 seconds * 6
    int bpm = beat_count * 6;

    // 4) Print the BPM result
    // (No decimal places needed)
    ESP_LOGI(TAG, "10s window: %d beats => %d BPM", beat_count, bpm);
  }
}

// -------------------------------------------------------
// 5) A FreeRTOS task that initializes the sensor and
//    periodically prints CO2/TVOC values
// -------------------------------------------------------
void ccs811_task(void *pvParams)
{
  // 5a) Init the sensor
  if (ccs811_init() < 0)
  {
    ESP_LOGE(TAG, "CCS811 init failed, aborting task");
    vTaskDelete(NULL); // end task
    return;
  }

  // 5b) Continuously read values
  while (1)
  {
    int co2, tvoc;
    if (ccs811_read_values(&co2, &tvoc))
    {
      ESP_LOGI(TAG, "CCS811 => eCO2=%d ppm, TVOC=%d ppb", co2, tvoc);
    }
    else
    {
      ESP_LOGW(TAG, "Data not ready or error bit set");
    }
    vTaskDelay(pdMS_TO_TICKS(1000)); // 1-second loop
  }
}

// -------------------------------------------------------
// 6) Standard ESP-IDF entry point
// -------------------------------------------------------
void app_main(void)
{
  i2c_master_init();
  // 2) Create the CCS811 reading task
  // xTaskCreate(ccs811_task, "ccs811_task", 2048, NULL, 5, NULL);
  // xTaskCreate(mpu6050_task, "mpu6050_task", 2048, NULL, 5, NULL);
  xTaskCreate(ky039_task, "ky039_task", 2048, NULL, 5, NULL);
}
