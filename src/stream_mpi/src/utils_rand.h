# include <stdbool.h>
# include "utils_instr.h"

/*
    Purely random access, random access within a window, different access offsets accross each window
*/
void* STREAM_fullyrand_copy(ssize_t *array_size, int *rd_percentage, int *pause, int *rand_range, enum WRITE_MODE write_mode, int access_size);

/*
    Pseudo random access, random access within a window, but same access offset accross each window
*/
void* STREAM_pseudorand_copy(ssize_t *array_size, int *rd_percentage, int *pause, int *rand_range, enum WRITE_MODE write_mode, int access_size);