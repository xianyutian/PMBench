# include <sys/mman.h>
# include <unistd.h>
# include <stdlib.h> 

#define FUNC_INTERNAL
#include "utils_instr.h"

// Generate read/write operations with specific offset
// (%r11+%rbx*8+disp) or (%r10+%rbx*8+disp)
void generate_instr_with_disp_unit(uint8_t* code, uint64_t* index, enum OPTYPE op_type, int disp){
    /*
     * add a load/store/nt_store instruction to code 
     * before calling this function, r11 register stores the base address of the array to be loaded
     * r11 register stores the base address of the array to be stored
     * index: index of code[] to be added
     * Generate a command in the following format:
     *      load: vmovupd disp(%r11,%rbx,8), %zmm0
     *      store: vmovupd %zmm1, disp(%r10,%rbx,8)
     *      nt-store: vmovntpd %zmm1, disp(%r10,%rbx,8)
    */
    code[*index] = 0x62;
    code[*index+1] = 0xd1;
    code[*index+2] = 0xfd;
    code[*index+3] = 0x48;
    
    
    // set opcode and SIB
    if (op_type == nt_store) {
        code[*index+4] = 0x2b;
        code[*index+6] = 0xda;   // SIB, (%r10+%rbx*8)
    }
    else if (op_type == load) {
        code[*index+4] = 0x10;
        code[*index+6] = 0xdb;   // SIB, (%r11+%rbx*8)
    }
        
    else if (op_type == store) {
        code[*index+4] = 0x11;
        code[*index+6] = 0xda;   // SIB, (%r10+%rbx*8)
    }
    
    // set Mod, disp
    if (disp == 0){    // no disp
        if (op_type == load)
            code[*index+5] = 0x04;  // zmm0, no disp
        else 
            code[*index+5] = 0x0c;   // zmm1, no disp
        *index = *index + 7;
    }     
    else if (disp <= 8128)  // disp8*N, N=64 for x86-64, requires disp8 to be less than 0x7f  
    {
        if (op_type == load)
            code[*index+5] = 0x44;  // zmm0, disp8*N
        else 
            code[*index+5] = 0x4c;   // zmm1, disp8*N
        code[*index+7] = disp / 64;   // disp
        *index = *index + 8;
    }
    else   // disp32
    {
        if (op_type == load)
            code[*index+5] = 0x84;  // zmm0, disp32
        else 
            code[*index+5] = 0x8c;   // zmm1, disp32
        // disp32
        code[*index+10] = (disp >> 24) & 0xFF;
        code[*index+9] = (disp >> 16) & 0xFF;
        code[*index+8] = (disp >> 8) & 0xFF;
        code[*index+7] = disp & 0xFF;
        *index = *index + 11;
    }

}

// Gneerate read/write operations with random offset in a specific range; return the offset
void generate_instr_with_random_range(uint8_t* code, uint64_t* index, enum OPTYPE op_type, enum WRITE_MODE write_mode, int range, int access_size){
    /*
     * add a load/store/nt_store instruction to code
     * before calling this function, r11 register stores the base address of the array to be loaded
     * r11 register stores the base address of the array to be stored
     * index: index of code[] to be added
     * Generate a command in the following format:
     *      load: vmovupd disp(%r11,%rbx,8), %zmm0
     *      store: vmovupd %zmm1, disp(%r10,%rbx,8)
     *      nt-store: vmovntpd %zmm1, disp(%r10,%rbx,8)
     *  where disp is randomly generated in range [0, range]
    */
    range = range / access_size;
    int random_addr = (rand()%range) * access_size;   // align to access_size

    int num_of_instr = access_size / ARRAY_ALIGNMENT;   // for example, 512B = 4 instructions a time
    for (int i = 0; i < num_of_instr; i++){
        generate_instr_with_disp_unit(code, index, op_type, random_addr+i*ARRAY_ALIGNMENT);
        if (op_type==store)
        {
            if (write_mode==STORE_CLWB)
                generate_clwb_with_disp_unit(code, index, random_addr+i*ARRAY_ALIGNMENT);
            else if (write_mode==STORE_FLUSH)
                generate_clflush_with_disp_unit(code, index, random_addr+i*ARRAY_ALIGNMENT);
            else if (write_mode==STORE_FLUSHOPT)
                generate_clflushopt_with_disp_unit(code, index, random_addr+i*ARRAY_ALIGNMENT);
        }
    }

}

// generate nop
void generate_nop(uint8_t* code, uint64_t* index, int pause){
    if (pause <=0)
        return;
    
    // mov $pause, %ecx
    code[*index] = 0xb9;
    code[*index+4] = (pause >> 24) & 0xFF;
    code[*index+3] = (pause >> 16) & 0xFF;
    code[*index+2] = (pause >> 8) & 0xFF;
    code[*index+1] = pause & 0xFF;
    *index = *index+5;

    code[*index] = 0x90;     // nop
    // dec %ecx
    code[*index+1] = 0xff;
    code[*index+2] = 0xc9;
    // jne: to the start of the loop
    code[*index+3] = 0x75;
    code[*index+4] = 0xfb;
    *index=*index+5;
}

// add $rand_range/8, %rbx
// cmp %r12, %rbx
// jb 0
void generate_next_loop(uint8_t* code, uint64_t* index, int range){
    // add $rand_range/8, %rbx
    code[*index] = 0x48;
    code[*index+2] = 0xc3;
    if (range/8 <= 127){
        code[*index+1] = 0x83;
        code[*index+3] = range/8;
        *index = *index+4;
    }
    else{
        code[*index+1] = 0x81;
        code[*index+6] = (range/8 >> 24) & 0xFF;
        code[*index+5] = (range/8 >> 16) & 0xFF;
        code[*index+4] = (range/8 >> 8) & 0xFF;
        code[*index+3] = range/8 & 0xFF;
        *index = *index+7;
    }

    // cmp %r12, %rbx
    code[*index] = 0x4c;
    code[*index+1] = 0x39;
    code[*index+2] = 0xe3;
    *index = *index+3;

    // jb
    if (*index <= 126)   // one byte of disp; short jump
    {
        code[*index] = 0x72;
        code[*index+1] = -(*index+2);    // the relative distance is the start address of the next instruction
        *index = *index+2;
    }else{       // four byte of disp; near jump
        code[*index] = 0x0f;
        code[*index+1] = 0x82;
        uint32_t disp = -(*index+6);
        code[*index+5] = (disp >> 24) & 0xFF;
        code[*index+4] = (disp >> 16) & 0xFF;
        code[*index+3] = (disp >> 8) & 0xFF;
        code[*index+2] = disp & 0xFF;
        *index = *index+6;
    }
}

void generate_window_move(uint8_t* code, uint64_t* index, int range){
    // add $rand_range/8, %rbx
    code[*index] = 0x48;
    code[*index+2] = 0xc3;
    if (range/8 <= 127){
        code[*index+1] = 0x83;
        code[*index+3] = range/8;
        *index = *index+4;
    }
    else{
        code[*index+1] = 0x81;
        code[*index+6] = (range/8 >> 24) & 0xFF;
        code[*index+5] = (range/8 >> 16) & 0xFF;
        code[*index+4] = (range/8 >> 8) & 0xFF;
        code[*index+3] = range/8 & 0xFF;
        *index = *index+7;
    }
}

// for 'stride' access mode, when generate_next_loop, jump to the start of current group
// 对于stride 每组100条指令 同一组内 按特定比例生成读写 然后访问100条之后跳转到当前组的开头 直到当前组结束 就开始生成新的一组指令
// add $rand_range/8, %rbx
// cmp %r12, %rbx
// jb to last loop
void generate_next_loop_with_old_index(uint8_t* code, uint64_t* index, int old_index, int range){
    // add $range/8, %rbx
    code[*index] = 0x48;
    code[*index+2] = 0xc3;
    if (range/8 <= 127){
        code[*index+1] = 0x83;
        code[*index+3] = range/8;
        *index = *index+4;
    }
    else{
        code[*index+1] = 0x81;
        code[*index+6] = (range/8 >> 24) & 0xFF;
        code[*index+5] = (range/8 >> 16) & 0xFF;
        code[*index+4] = (range/8 >> 8) & 0xFF;
        code[*index+3] = range/8 & 0xFF;
        *index = *index+7;
    }

    // cmp %r12, %rbx
    code[*index] = 0x4c;
    code[*index+1] = 0x39;
    code[*index+2] = 0xe3;
    *index = *index+3;

    // jb
    if (*index <= 126)   // one byte of disp; short jump
    {
        code[*index] = 0x72;
        code[*index+1] = -(*index+2-old_index);    // the relative distance is the start address of the next instruction-old_index
        *index = *index+2;
    }else{       // four byte of disp; near jump
        code[*index] = 0x0f;
        code[*index+1] = 0x82;
        uint32_t disp = -(*index+6-old_index);
        code[*index+5] = (disp >> 24) & 0xFF;
        code[*index+4] = (disp >> 16) & 0xFF;
        code[*index+3] = (disp >> 8) & 0xFF;
        code[*index+2] = disp & 0xFF;
        *index = *index+6;
    }
}

// clwb disp(%r10,%rbx,8)
void generate_clwb_with_disp_unit(uint8_t* code, uint64_t* index, int disp){
    code[*index] = 0x66;
    code[*index+1] = 0x41;
    code[*index+2] = 0x0f;
    code[*index+3] = 0xae;

    code[*index+5] = 0xda;   // SIB

    // displacement
    if (disp == 0){
        code[*index+4] = 0x34;
        *index = *index + 6;
    }
    else if (disp <= 127){
        code[*index+4] = 0x74;
        code[*index+6] = disp;
        *index = *index + 7;
    }
    else{
        code[*index+4] = 0xb4;
        code[*index+9] = (disp >> 24) & 0xFF;
        code[*index+8] = (disp >> 16) & 0xFF;
        code[*index+7] = (disp >> 8) & 0xFF;
        code[*index+6] = disp & 0xFF;
        *index = *index + 10;
    }
}

// clflush disp(%r10,%rbx,8)
void generate_clflush_with_disp_unit(uint8_t* code, uint64_t* index, int disp){
    code[*index] = 0x41;
    code[*index+1] = 0x0f;
    code[*index+2] = 0xae;

    code[*index+4] = 0xda;   // SIB

    // displacement
    if (disp == 0){
        code[*index+3] = 0x3c;
        *index = *index + 5;
    }
    else if (disp <= 127){
        code[*index+3] = 0x7c;
        code[*index+5] = disp;
        *index = *index + 6;
    }
    else{
        code[*index+3] = 0xbc;
        code[*index+8] = (disp >> 24) & 0xFF;
        code[*index+7] = (disp >> 16) & 0xFF;
        code[*index+6] = (disp >> 8) & 0xFF;
        code[*index+5] = disp & 0xFF;
        *index = *index + 9;
    }
}

// clflushopt disp(%r10,%rbx,8)
void generate_clflushopt_with_disp_unit(uint8_t* code, uint64_t* index, int disp){
    code[*index] = 0x66;
    code[*index+1] = 0x41;
    code[*index+2] = 0x0f;
    code[*index+3] = 0xae;

    code[*index+5] = 0xda;   // SIB

    // displacement
    if (disp == 0){
        code[*index+4] = 0x3c;
        *index = *index + 6;
    }
    else if (disp <= 127){
        code[*index+4] = 0x7c;
        code[*index+6] = disp;
        *index = *index + 7;
    }
    else{
        code[*index+4] = 0xbc;
        code[*index+9] = (disp >> 24) & 0xFF;
        code[*index+8] = (disp >> 16) & 0xFF;
        code[*index+7] = (disp >> 8) & 0xFF;
        code[*index+6] = disp & 0xFF;
        *index = *index + 10;
    }
}

// Based on the access size and cache line size, it issues several consecutive instructions.
// For example, when access_size=128, it means issuing 2 64-byte access commands at once
void generate_instr_with_disp(uint8_t* code, uint64_t* index, enum OPTYPE op_type, enum WRITE_MODE write_mode, int disp, int access_size){
    int num_of_instr = access_size / ARRAY_ALIGNMENT;

    for (int i = 0; i < num_of_instr; i++){
        generate_instr_with_disp_unit(code, index, op_type, disp+i*ARRAY_ALIGNMENT);
        if (op_type==store){
            if (write_mode==STORE_CLWB)
                generate_clwb_with_disp_unit(code, index, disp+i*ARRAY_ALIGNMENT);
            else if (write_mode==STORE_FLUSH)
                generate_clflush_with_disp_unit(code, index, disp+i*ARRAY_ALIGNMENT);
            else if (write_mode==STORE_FLUSHOPT)
                generate_clflushopt_with_disp_unit(code, index, disp+i*ARRAY_ALIGNMENT);
        }
    
    }
}

void* alloc_executable_memory(size_t size) {
    void* ptr = mmap(NULL, size, PROT_READ | PROT_WRITE | PROT_EXEC,
                    MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return ptr;
}
