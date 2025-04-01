#include "ring_buffer.h"
#include <string.h>

#define MAX_RECORDS 50

static sensor_record_t g_record_buffer[MAX_RECORDS];
static int g_record_count  = 0;
static int g_read_index    = 0;
static int g_write_index   = 0;

void add_record(int co2, int bpm, int steps, const char *ts)
{
    if (g_record_count >= MAX_RECORDS) {
        g_read_index = (g_read_index + 1) % MAX_RECORDS;
        g_record_count--;
    }

    sensor_record_t *r = &g_record_buffer[g_write_index];
    r->co2       = co2;
    r->bpm       = bpm;
    r->steps     = steps;
    strncpy(r->timestamp, ts, TIMESTAMP_STR_LEN - 1);
    r->timestamp[TIMESTAMP_STR_LEN - 1] = '\0'; // ensure null-terminator

    g_write_index = (g_write_index + 1) % MAX_RECORDS;
    g_record_count++;
}

int get_record_count(void)
{
    return g_record_count;
}

bool peek_record(sensor_record_t *out)
{
    if (g_record_count == 0) {
        return false;
    }
    *out = g_record_buffer[g_read_index];
    return true;
}

bool remove_oldest_record(void)
{
    if (g_record_count == 0) {
        return false;
    }
    g_read_index = (g_read_index + 1) % MAX_RECORDS;
    g_record_count--;
    return true;
}
