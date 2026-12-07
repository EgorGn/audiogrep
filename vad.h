#ifndef VAD_H
#define VAD_H

#include <stddef.h>
#include <stdint.h>

double calculate_rms(int16_t *samples, size_t sample_count);
double rms_to_dbfs(double rms);

#endif
