// Functions Commonly Used to Generate Instructions
# include <stdint.h>
# include <unistd.h>
# include <stdbool.h>

#ifndef ARRAY_ALIGNMENT
    #define ARRAY_ALIGNMENT 64
#endif

#ifndef UTILS_INSTR_H
#define UTILS_INSTR_H

enum OPTYPE{
    load,
    store,
    nt_store
};
void* alloc_executable_memory(size_t size);
void generate_instr(uint8_t* code, int* index, enum OPTYPE op_type, int range);
void generate_instr_with_disp(uint8_t* code, int* index, enum OPTYPE op_type, int disp);
void generate_nop(uint8_t* code, int* index, int pause);
void generate_next_loop(uint8_t* code, int* index, int range);
void generate_next_loop_with_old_index(uint8_t* code, int* index, int old_index, int range);
void generate_window_move(uint8_t* code, int* index, int range);

#endif