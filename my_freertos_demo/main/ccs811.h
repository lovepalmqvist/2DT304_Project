#ifndef CCS811_H
#define CCS811_H

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// The main functions for the CCS811 sensor
int ccs811_init(void);
int ccs811_read_values(int *eCO2, int *TVOC);
void ccs811_task(void *pvParams);

#ifdef __cplusplus
}
#endif

#endif /* CCS811_H */
