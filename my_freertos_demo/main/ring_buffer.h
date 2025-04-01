#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdbool.h>

#define TIMESTAMP_STR_LEN 32

typedef struct {
    int co2;
    int bpm;
    int steps;
    char timestamp[TIMESTAMP_STR_LEN]; // store date/time as ASCII
} sensor_record_t;

void add_record(int co2, int bpm, int steps, const char *ts);
bool peek_record(sensor_record_t *out);
bool remove_oldest_record(void);
int  get_record_count(void);

#endif
