#ifndef I2C_HELPERS_H
#define I2C_HELPERS_H

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

void i2c_master_init(void);
esp_err_t i2c_write(uint8_t devAddr, const uint8_t *data, size_t len);
esp_err_t i2c_read (uint8_t devAddr, uint8_t *data, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* I2C_HELPERS_H */
