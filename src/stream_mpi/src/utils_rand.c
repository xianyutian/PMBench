# include <stdio.h>
# include <unistd.h>
# include <sys/mman.h>
# include <stdlib.h>
# include <stdint.h>
# include <string.h>
# include <time.h>

# include "utils_rand.h"
# include "utils_instr.h"

void* STREAM_fullyrand_copy(ssize_t *array_size, int *rd_percentage, int *pause, int *rand_range, bool is_nt_store){
    int index=0;
    srand(time(0));
    // Adjust the number of commands to access the address in the window according to the size of the window
    // eg. rand_range=6400 with 100 instructions; rand_range=12800 with 200 instructions
    // total_inst_num is set to a multiple of 100 for easy control of read/write ratios.
    int total_inst_num = *rand_range / ARRAY_ALIGNMENT / 100 * 100;
    ssize_t code_size = 11*(*array_size/8) + (ssize_t)1/6.0*(*array_size/8)*30;
    
    void* exec_mem = alloc_executable_memory(code_size);
    uint8_t* code = (uint8_t*)exec_mem;

    // write op_type
    enum OPTYPE write_type = store;
    if (is_nt_store)
        write_type = nt_store;

    for (ssize_t i = 0; i < *array_size; i=i+*rand_range/8)
    {
        if (*rd_percentage <= 50)
        {
            int times;
            if (*rd_percentage == 0)
                times = total_inst_num;
            else
                times = (100 - *rd_percentage) / *rd_percentage;
            int inst_num = 0;
                
            // (times+1)*rd_percentage
            for (size_t i = 0; i < *rd_percentage; i++)
            {
                for (size_t j = 0; j < times; j++){
                    generate_instr(code, &index, write_type, *rand_range);
                    inst_num++;
                    if (inst_num %6 == 0)
                        generate_nop(code, &index, *pause);
                }
                generate_instr(code, &index, load, *rand_range);
                inst_num++;
                if (inst_num %6 == 0)
                    generate_nop(code, &index, *pause);
            }
            
            while (inst_num < total_inst_num)
            {
                generate_instr(code, &index, write_type, *rand_range);
                inst_num++;
                if (inst_num % 6 == 0)
                    generate_nop(code, &index, *pause);
            }

            if (total_inst_num %6 != 0)
                generate_nop(code, &index, *pause);
        }
        else
        {
            int times;
            if (*rd_percentage == 100)
                times = total_inst_num;
            else
                times = *rd_percentage / (100 - *rd_percentage);
            int inst_num = 0;
            
            // (times+1)*wr_percentage
            for (size_t i = 0; i < 100-*rd_percentage; i++)
            {
                for (size_t j = 0; j < times; j++){
                    generate_instr(code, &index, load, *rand_range);
                    inst_num++;
                    if (inst_num %6 == 0)
                        generate_nop(code, &index, *pause);
                }
                generate_instr(code, &index, write_type, *rand_range);
                inst_num++;
                if (inst_num % 6 == 0)
                    generate_nop(code, &index, *pause);
            }
            
            while (inst_num < total_inst_num)
            {
                generate_instr(code, &index, load, *rand_range);
                inst_num++;
                if (inst_num % 6 == 0)
                    generate_nop(code, &index, *pause);
            }

            if (total_inst_num %6 != 0)
                generate_nop(code, &index, *pause);
        }

        generate_window_move(code, &index, *rand_range);
    }

    // generate_next_loop(code, &index, *rand_range);
    
    // ret
    code[index++] = 0xc3;

    return exec_mem;
}

void* STREAM_pseudorand_copy(ssize_t *array_size, int *rd_percentage, int *pause, int *rand_range, bool is_nt_store){
    int index=0;
    srand(time(0));
    
    int total_inst_num = 100;
    int code_size = 5000;
    
    void* exec_mem = alloc_executable_memory(code_size);
    uint8_t* code = (uint8_t*)exec_mem;
    
    // write op_type
    enum OPTYPE write_type = store;
    if (is_nt_store)
        write_type = nt_store;

    if (*rd_percentage <= 50)
    {
        int times;
        if (*rd_percentage == 0)
            times = total_inst_num;
        else
            times = (100 - *rd_percentage) / *rd_percentage;
        int inst_num = 0;
            
        // (times+1)*rd_percentage
        for (size_t i = 0; i < *rd_percentage; i++)
        {
            for (size_t j = 0; j < times; j++){
                generate_instr(code, &index, write_type, *rand_range);
                inst_num++;
                if (inst_num %6 == 0)
                    generate_nop(code, &index, *pause);
            }
            generate_instr(code, &index, load, *rand_range);
            inst_num++;
            if (inst_num %6 == 0)
                generate_nop(code, &index, *pause);
        }
        
        while (inst_num < total_inst_num)
        {
            generate_instr(code, &index, write_type, *rand_range);
            inst_num++;
            if (inst_num % 6 == 0)
                generate_nop(code, &index, *pause);
        }

        if (total_inst_num %6 != 0)
            generate_nop(code, &index, *pause);
    }
    else
    {
        int times;
        if (*rd_percentage == 100)
            times = total_inst_num;
        else
            times = *rd_percentage / (100 - *rd_percentage);
        int inst_num = 0;
        
        // (times+1)*wr_percentage
        for (size_t i = 0; i < 100-*rd_percentage; i++)
        {
            for (size_t j = 0; j < times; j++){
                generate_instr(code, &index, load, *rand_range);
                inst_num++;
                if (inst_num %6 == 0)
                    generate_nop(code, &index, *pause);
            }
            generate_instr(code, &index, write_type, *rand_range);
            inst_num++;
            if (inst_num % 6 == 0)
                generate_nop(code, &index, *pause);
        }
        
        while (inst_num < total_inst_num)
        {
            generate_instr(code, &index, load, *rand_range);
            inst_num++;
            if (inst_num % 6 == 0)
                generate_nop(code, &index, *pause);
        }

        if (total_inst_num %6 != 0)
            generate_nop(code, &index, *pause);
    }

    generate_next_loop(code, &index, *rand_range);
    
    // ret
    code[index++] = 0xc3;

    return exec_mem;
}
