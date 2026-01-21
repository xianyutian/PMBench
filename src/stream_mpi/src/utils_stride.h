# include <stdbool.h>
# include <stdio.h>
# include <unistd.h>

void* STREAM_stride_copy(ssize_t *array_size, int *rd_percentage, int *pause, int *stride, bool is_nt_store);