# include <stdio.h>
# include <unistd.h>
# include <sys/mman.h>
# include <stdlib.h>
# include <stdint.h>
# include <string.h>
# include <time.h>

# include "utils_rand.h"

#ifndef STREAM_TYPE
    #define STREAM_TYPE double
#endif

// array_size: num of array elements
void* STREAM_fullyrand_copy(ssize_t *array_size, int *rd_percentage, int *pause, int *rand_range, enum WRITE_MODE write_mode, int access_size){
    uint64_t index=0;
    srand(time(0));
    // Adjust the number of commands to access the address in the window according to the size of the window
    // eg. rand_range=6400 with 100 instructions; rand_range=12800 with 200 instructions
    // total_inst_num is set to a multiple of 100 for easy control of read/write ratios.
    int total_inst_num = *rand_range / access_size / 100 * 100;        // 平均情况下 窗口内的每个数组元素访问一次
    // num_of_groups = ceil(*array_size*8/*rand_range)
    int num_of_groups = ((*array_size*8+*rand_range-1) / *rand_range);     // round up; calculate how many windows the array can provide
    
    ssize_t code_size;      // Byte
    if (write_mode==STORE || write_mode==NT_STORE)
        // 一条load, store指令最多占11字节
        // 每个组，每100条load, store指令之间有16组nop指令，一组nop指令不超过10字节（nop和jne）
        // 原来的ssize_t code_size = 11*(*array_size/8) + (ssize_t)1/6.0*(*array_size/8)*30;
        // 如果access_size不等于64，则每条读/写指令相当于 access_size/ARRAY_ALIGNMENT 条指令
        // 加强制数据转换，避免数据溢出
        code_size = (int64_t)access_size/ARRAY_ALIGNMENT*11*total_inst_num*num_of_groups + (int64_t)num_of_groups*(10+total_inst_num/100*16*10);
    else
        code_size = (int64_t)access_size/ARRAY_ALIGNMENT*21*total_inst_num*num_of_groups + (int64_t)num_of_groups*(10+total_inst_num/100*16*10);
    void* exec_mem = alloc_executable_memory(code_size);
    uint8_t* code = (uint8_t*)exec_mem;

    // write op_type
    enum OPTYPE write_type = store;
    if (write_mode==NT_STORE)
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
                    // store
                    int random_addr = generate_instr_with_random_range(code, &index, write_type, *rand_range, access_size);
                    // if need to write back the cacheline
                    if (write_mode==STORE_CLWB)
                        generate_clwb_with_disp(code, &index, random_addr, access_size);
                    else if (write_mode==STORE_FLUSH)
                        generate_clflush_with_disp(code, &index, random_addr, access_size);
                    else if (write_mode==STORE_FLUSHOPT)
                        generate_clflushopt_with_disp(code, &index, random_addr, access_size);
                    inst_num++;
                    if (inst_num %6 == 0)
                        generate_nop(code, &index, *pause);
                }
                generate_instr_with_random_range(code, &index, load, *rand_range, access_size);
                inst_num++;
                if (inst_num %6 == 0)
                    generate_nop(code, &index, *pause);
            }
            
            while (inst_num < total_inst_num)
            {
                int random_addr = generate_instr_with_random_range(code, &index, write_type, *rand_range, access_size);
                if (write_mode==STORE_CLWB)
                    generate_clwb_with_disp(code, &index, random_addr, access_size);
                else if (write_mode==STORE_FLUSH)
                    generate_clflush_with_disp(code, &index, random_addr, access_size);
                else if (write_mode==STORE_FLUSHOPT)
                    generate_clflushopt_with_disp(code, &index, random_addr, access_size);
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
                    generate_instr_with_random_range(code, &index, load, *rand_range, access_size);
                    inst_num++;
                    if (inst_num %6 == 0)
                        generate_nop(code, &index, *pause);
                }
                int random_addr = generate_instr_with_random_range(code, &index, write_type, *rand_range, access_size);
                if (write_mode==STORE_CLWB)
                    generate_clwb_with_disp(code, &index, random_addr, access_size);
                else if (write_mode==STORE_FLUSH)
                    generate_clflush_with_disp(code, &index, random_addr, access_size);
                else if (write_mode==STORE_FLUSHOPT)
                    generate_clflushopt_with_disp(code, &index, random_addr, access_size);
                inst_num++;
                if (inst_num % 6 == 0)
                    generate_nop(code, &index, *pause);
            }
            
            while (inst_num < total_inst_num)
            {
                generate_instr_with_random_range(code, &index, load, *rand_range, access_size);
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

void* STREAM_pseudorand_copy(ssize_t *array_size, int *rd_percentage, int *pause, int *rand_range, enum WRITE_MODE write_mode, int access_size){
    uint64_t index=0;
    srand(time(0));
    
    int total_inst_num = 100;
    int code_size = 5000*(access_size/ARRAY_ALIGNMENT);
    
    void* exec_mem = alloc_executable_memory(code_size);
    uint8_t* code = (uint8_t*)exec_mem;
    
    // write op_type
    enum OPTYPE write_type = store;
    if (write_mode==NT_STORE)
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
                int random_addr = generate_instr_with_random_range(code, &index, write_type, *rand_range, access_size);
                if (write_mode==STORE_CLWB)
                    generate_clwb_with_disp(code, &index, random_addr, access_size);
                else if (write_mode==STORE_FLUSH)
                    generate_clflush_with_disp(code, &index, random_addr, access_size);
                else if (write_mode==STORE_FLUSHOPT)
                    generate_clflushopt_with_disp(code, &index, random_addr, access_size);
                inst_num++;
                if (inst_num %6 == 0)
                    generate_nop(code, &index, *pause);
            }
            generate_instr_with_random_range(code, &index, load, *rand_range, access_size);
            inst_num++;
            if (inst_num %6 == 0)
                generate_nop(code, &index, *pause);
        }
        
        while (inst_num < total_inst_num)
        {
            int random_addr = generate_instr_with_random_range(code, &index, write_type, *rand_range, access_size);
            if (write_mode==STORE_CLWB)
                generate_clwb_with_disp(code, &index, random_addr, access_size);
            else if (write_mode==STORE_FLUSH)
                generate_clflush_with_disp(code, &index, random_addr, access_size);
            else if (write_mode==STORE_FLUSHOPT)
                generate_clflushopt_with_disp(code, &index, random_addr, access_size);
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
                generate_instr_with_random_range(code, &index, load, *rand_range, access_size);
                inst_num++;
                if (inst_num %6 == 0)
                    generate_nop(code, &index, *pause);
            }
            int random_addr = generate_instr_with_random_range(code, &index, write_type, *rand_range, access_size);
            if (write_mode==STORE_CLWB)
                generate_clwb_with_disp(code, &index, random_addr, access_size);
            else if (write_mode==STORE_FLUSH)
                generate_clflush_with_disp(code, &index, random_addr, access_size);
            else if (write_mode==STORE_FLUSHOPT)
                generate_clflushopt_with_disp(code, &index, random_addr, access_size);
            inst_num++;
            if (inst_num % 6 == 0)
                generate_nop(code, &index, *pause);
        }
        
        while (inst_num < total_inst_num)
        {
            generate_instr_with_random_range(code, &index, load, *rand_range, access_size);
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
