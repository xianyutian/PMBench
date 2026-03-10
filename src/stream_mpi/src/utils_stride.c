# include "utils_stride.h"


// mov $0, %rbx
void generate_state_reset_instr(uint8_t* code, uint64_t* index){
    code[*index] = 0x48;
    code[*index+1] = 0xc7;
    code[*index+2] = 0xc3;
    code[*index+3] = 0x00;
    code[*index+4] = 0x00;
    code[*index+5] = 0x00;
    code[*index+6] = 0x00;
    *index = *index+7;
}

// read/write in the following manner:(when stride=512)
// 0, 512*1, 512*2, 512*3, ...
// 64, 64+512*1, 64+512*2, 64+512*3, ...
// 128, 128+512*1, ...
// ...
// 448, 448+512*1, 118+512*2, ... 
void* STREAM_stride_copy(ssize_t *array_size, int *rd_percentage, int *pause, int *stride, enum WRITE_MODE write_mode, int access_size){
    uint64_t index=0;
    
    int code_size = 4000*(*stride/ARRAY_ALIGNMENT)*(access_size/ARRAY_ALIGNMENT);       // 每组100条，最多4000行
    void* exec_mem = alloc_executable_memory(code_size);
    uint8_t* code = (uint8_t*)exec_mem;

    // write op_type
    enum OPTYPE write_type = store;
    if (write_mode==NT_STORE)
        write_type = nt_store;
    
    int upper_loop = *stride / ARRAY_ALIGNMENT;  // 分成了几组
    int old_index=0;
    for (int group = 0; group < upper_loop; group++)
    {
        int total_inst_num = 100;
        int read_inst_num = 0;
        int write_inst_num = 0;
        if (*rd_percentage <= 50)
        {
            int times;
            if (*rd_percentage == 0)
                times = total_inst_num;
            else
                times = (100 - *rd_percentage) / *rd_percentage;
            
            // (times+1)*rd_percentage
            for (size_t i = 0; i < *rd_percentage; i++)
            {
                for (size_t j = 0; j < times; j++){
                    int disp = group*ARRAY_ALIGNMENT+*stride*write_inst_num;
                    generate_instr_with_disp(code, &index, write_type, disp, access_size);
                    if (write_mode==STORE_CLWB)
                        generate_clwb_with_disp(code, &index, disp, access_size);
                    else if (write_mode==STORE_FLUSH)
                        generate_clflush_with_disp(code, &index, disp, access_size);
                    else if (write_mode==STORE_FLUSHOPT)
                        generate_clflushopt_with_disp(code, &index, disp, access_size);
                    write_inst_num++;
                    if ((read_inst_num+write_inst_num) %6 == 0)
                        generate_nop(code, &index, *pause);
                }
                generate_instr_with_disp(code, &index, load, group*ARRAY_ALIGNMENT+*stride*read_inst_num, access_size);
                read_inst_num++;
                if ((read_inst_num+write_inst_num) %6 == 0)
                    generate_nop(code, &index, *pause);
            }
            
            while ((read_inst_num+write_inst_num) < total_inst_num)
            {
                int disp = group*ARRAY_ALIGNMENT+*stride*write_inst_num;
                generate_instr_with_disp(code, &index, write_type, disp, access_size);
                if (write_mode==STORE_CLWB)
                    generate_clwb_with_disp(code, &index, disp, access_size);
                else if (write_mode==STORE_FLUSH)
                    generate_clflush_with_disp(code, &index, disp, access_size);
                else if (write_mode==STORE_FLUSHOPT)
                    generate_clflushopt_with_disp(code, &index, disp, access_size);
                write_inst_num++;
                if (write_inst_num % 6 == 0)
                    generate_nop(code, &index, *pause);
            }

            if (total_inst_num %6 != 0)
                generate_nop(code, &index, *pause);

            generate_next_loop_with_old_index(code, &index, old_index, *stride*write_inst_num);  
        }
        else  // rd_percentage > 50
        {
            int times;
            if (*rd_percentage == 100)
                times = total_inst_num;
            else
                times = *rd_percentage / (100 - *rd_percentage);
            
            // (times+1)*wr_percentage
            for (size_t i = 0; i < 100-*rd_percentage; i++)
            {
                for (size_t j = 0; j < times; j++){
                    generate_instr_with_disp(code, &index, load, group*ARRAY_ALIGNMENT+*stride*read_inst_num, access_size);
                    read_inst_num++;
                    if ((read_inst_num+write_inst_num) %6 == 0)
                        generate_nop(code, &index, *pause);
                }
                int disp = group*ARRAY_ALIGNMENT+*stride*write_inst_num;
                generate_instr_with_disp(code, &index, write_type, disp, access_size);
                if (write_mode==STORE_CLWB)
                    generate_clwb_with_disp(code, &index, disp, access_size);
                else if (write_mode==STORE_FLUSH)
                    generate_clflush_with_disp(code, &index, disp, access_size);
                else if (write_mode==STORE_FLUSHOPT)
                    generate_clflushopt_with_disp(code, &index, disp, access_size);
                write_inst_num++;
                if ((read_inst_num+write_inst_num) % 6 == 0)
                    generate_nop(code, &index, *pause);
            }
            
            while ((read_inst_num+write_inst_num) < total_inst_num)
            {
                generate_instr_with_disp(code, &index, load, group*ARRAY_ALIGNMENT+*stride*read_inst_num, access_size);
                read_inst_num++;
                if ((read_inst_num+write_inst_num) % 6 == 0)
                    generate_nop(code, &index, *pause);
            }

            if (total_inst_num %6 != 0)
                generate_nop(code, &index, *pause);

            generate_next_loop_with_old_index(code, &index, old_index, *stride*read_inst_num);
        }
        generate_state_reset_instr(code, &index);
        old_index = index;
    }
    
    // ret
    code[index++] = 0xc3;

    return exec_mem;
}