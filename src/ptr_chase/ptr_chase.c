/*
 * Copyright (c) 2024, Barcelona Supercomputing Center
 * Contact: pouya.esmaili    [at] bsc [dot] es
 *          petar.radojkovic [at] bsc [dot] es
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *     * Redistributions of source code must retain the above copyright notice,
 *       this list of conditions and the following disclaimer.
 *
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *
 *     * Neither the name of the copyright holder nor the names
 *       of its contributors may be used to endorse or promote products
 *       derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdlib.h>
#include <stdio.h>
#include <fstream>
#include <iostream>
#include <cstdint>

#include <sys/mman.h> // for mmap
#include "perf_helper.h"
#include <cassert>

using namespace std;

#ifndef ARRAY_ELEMS
#pragma message "ARRAY_ELEMS not defined. Using the default value."
#define ARRAY_ELEMS 524288
#endif

#ifndef CACHE_LINE
#define CACHE_LINE 64
#endif

#ifndef TSC_FREQ_GHZ
#define TSC_FREQ_GHZ 2.4
#endif

#ifndef NUM_INSTRUCTIONS
#define NUM_INSTRUCTIONS 100000000
#endif

// 每追逐CHASE_INTERVAL个元素，进行延迟的测量和记录
#ifndef CHASE_INTERVAL
#define CHASE_INTERVAL 8
#endif

// 用来记录延迟的元素个数 是一个累计频率分布表
#ifndef NUM_RECORDS
#define NUM_RECORDS 10000
#endif

#ifndef RECORD_NUMA_NODE
#define RECORD_NUMA_NODE 0
#endif

struct line{
    struct line *next; // 8 byte
    uint8_t pad[CACHE_LINE-8];
};

struct line *myarray;

// 从start开始 追逐num_chase_block个元素
uint64_t op_ptr_chase(struct line* array_base, uint64_t start_offset, uint64_t num_chase_block) {
    uint64_t t_start = 0, t_end = 0;
    asm volatile(
        "mov %[array_base], %%r11\n"    // base_addr
        "mov %[start_offset], %%r10\n"       // 从当前元素开始访问 mov %[next], %%r10
        "xor %%rbx, %%rbx\n"   // 清0，rbx用于统计追逐的次数
        TIMING_BEGIN   // 用到rax, rdx, r9, r8, rcx
        "LOOP_CHASE: \n"
        "mov (%%r11, %%r10), %%r10\n"
        "inc %%rbx \n"         // 加1
        "cmp %[num_chase_block], %%rbx\n"
        "jl LOOP_CHASE \n"
        TIMING_END   // rax, rdx, r9, r8, rcx
        :[t_start] "=r" (t_start), [t_end] "=r" (t_end)
        :[array_base] "r" (array_base), [start_offset] "r" (start_offset), [num_chase_block] "r" (num_chase_block)
        :"%rax", "%rdx", "%rcx", "rbx", "%r8", "%r9", "%r10", "%r11", "memory" // 显式列出所有被修改的寄存器
    );
    return (t_end - t_start);
}

int main(int argc, char *argv[]) {
    // int chase_interval = 16777216;
    // int chase_interval = 8;
    int r;
    uint64_t array_bytes=((uint64_t) ARRAY_ELEMS ) * CACHE_LINE; // get the size of the array in bytes (num of elements of the size of the struct)
    r = posix_memalign((void **)&myarray, CACHE_LINE, array_bytes); // allocate a space in mem to receive the amount of information calculated
    if (r != 0) {
        printf("Allocation of array failed, return code is %d\n",r);
        exit(1);
    }
    
    // Store the distribution of latencies. 
    // For example, record_array[100] represents the number of occurrences where the measured latency is 100
    int* record_array;
    int ret = init_buf(NUM_RECORDS*sizeof(int), RECORD_NUMA_NODE, &record_array);
    if (ret < 0) {
      cout << "ERROR init_buf (records)" << endl;
      free(myarray);
      exit(1);
    }

    ifstream inputFile ("array.dat");
    if (!inputFile.is_open()) {
        printf("Random walk file cannot be located.\n");
        free(myarray);
        exit(1);
    }

    // generating input of pointer chasing...
    // insert next entry of line from the file.
    // A circular linked list where the head and tail are connected.
    for (uint64_t i = 0; i < ARRAY_ELEMS; ++i)
    {
        uint64_t tmp;
        inputFile >> tmp;
        myarray[i].next = (struct line *) tmp;
    }


    
    uint64_t result;
    uint64_t result_ns;
    uint64_t cnt = 0;
    uint64_t latency_sum = 0;

    for (u_int64_t i = 0; i < NUM_INSTRUCTIONS; i=i+CHASE_INTERVAL)
    {
        u_int64_t offset_elem = i % ARRAY_ELEMS;
        result = op_ptr_chase(myarray, offset_elem*CACHE_LINE, CHASE_INTERVAL);
        result_ns = (double)result / TSC_FREQ_GHZ / CHASE_INTERVAL;   // transfer cycle to ns
        if (result_ns < NUM_RECORDS-1)
            record_array[result_ns]++;
        else
            record_array[NUM_RECORDS-1]++;
        
        latency_sum += result_ns;
        cnt+=1;
    }
    
    // #ifdef OUTPUT_CDF
    // {
    //     for (int i = 0; i < NUM_RECORDS; i++)
    //         cout << record_array[i] << endl;
    // }
    // #else
    // {
    //     cout << "array_bytes: " << array_bytes << endl; 
    //     cout << "chase interval: " << CHASE_INTERVAL << endl;
    //     cout << "chase count: " << cnt << endl;
    //     cout << "avg mem latency: " << latency_sum/cnt << endl;
    //     // calculate tail latency
    //     int p90_latency = calculatePercent(record_array, NUM_RECORDS, cnt, 0.90);
    //     int p99_latency = calculatePercent(record_array, NUM_RECORDS, cnt, 0.99);
    //     int p99_9_latency = calculatePercent(record_array, NUM_RECORDS, cnt, 0.999);
    //     int p99_99_latency = calculatePercent(record_array, NUM_RECORDS, cnt, 0.9999);
        
    //     cout << "p90 latency: " << p90_latency << endl;
    //     cout << "p99 latency: " << p99_latency << endl;
    //     cout << "p99_9_latency: " << p99_9_latency << endl;
    //     cout << "p99_99_latency: " << p99_99_latency << endl;
    // }
    // #endif

    #ifdef OUTPUT_CDF
    {
        for (int i = 0; i < NUM_RECORDS; i++)
            cout << record_array[i] << endl;
    }
    #endif

    cout << "array_bytes: " << array_bytes << endl; 
    cout << "chase interval: " << CHASE_INTERVAL << endl;
    cout << "chase count: " << cnt << endl;
    cout << "avg mem latency: " << latency_sum/cnt << endl;
    // calculate tail latency
    int p90_latency = calculatePercent(record_array, NUM_RECORDS, cnt, 0.90);
    int p99_latency = calculatePercent(record_array, NUM_RECORDS, cnt, 0.99);
    int p99_9_latency = calculatePercent(record_array, NUM_RECORDS, cnt, 0.999);
    int p99_99_latency = calculatePercent(record_array, NUM_RECORDS, cnt, 0.9999);
   
    cout << "p90 latency: " << p90_latency << endl;
    cout << "p99 latency: " << p99_latency << endl;
    cout << "p99_9_latency: " << p99_9_latency << endl;
    cout << "p99_99_latency: " << p99_99_latency << endl;

    free(myarray);
    printf("Done walking!\n");
    return 0;
}
