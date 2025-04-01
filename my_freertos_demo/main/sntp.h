#ifndef SNTP_H
#define SNTP_H

#ifdef __cplusplus
extern "C" {
#endif

void initialize_sntp(void);
void wait_for_time(void);

#ifdef __cplusplus
}
#endif

#endif // SNTP_H
