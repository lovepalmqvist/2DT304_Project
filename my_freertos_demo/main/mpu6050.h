#ifndef MPU6050_H
#define MPU6050_H

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t mpu6050_init(void);
int16_t   mpu6050_read_raw(uint8_t highReg);
void      mpu6050_task(void *pvParam);

#ifdef __cplusplus
}
#endif

#endif /* MPU6050_H */
