#ifndef NVS_HELPERS_H
#define NVS_HELPERS_H

#ifdef __cplusplus
extern "C" {
#endif

int  load_bpm_from_nvs(void);
void store_bpm_to_nvs(int steps);

#ifdef __cplusplus
}
#endif

#endif // NVS_HELPERS_H
