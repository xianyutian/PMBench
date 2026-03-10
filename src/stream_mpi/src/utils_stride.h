# include <stdbool.h>
# include <stdio.h>
# include <unistd.h>
# include "utils_instr.h"

void* STREAM_stride_copy(ssize_t *array_size, int *rd_percentage, int *pause, int *stride, enum WRITE_MODE write_mode, int access_size);