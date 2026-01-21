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

#ifndef PERF_HELPER_H_
#define PERF_HELPER_H_

#include <cstdint> // include this header for uint64_t
#include <numa.h>    // for numa_alloc_onnode
#include <unistd.h> // for getpagesize

#define TIMING_BEGIN \
  "mfence \n" \
  "rdtscp \n" \
  "lfence \n" \
  "mov %%edx, %%r9d \n" \
  "mov %%eax, %%r8d \n"

#define TIMING_END \
  "mfence \n" \
  "rdtscp \n" \
  "lfence \n" \
  "shl $32, %%rdx \n" \
  "or  %%rax, %%rdx \n" \
  "mov %%r9d, %%eax \n" \
  "shl $32, %%rax \n" \
  "or  %%r8, %%rax \n" \
  "mov %%rax, %[t_start] \n" \
  "mov %%rdx, %[t_end] \n"

#endif

// 在指定numa节点上分配一段内存，并通过页预取，优化后续内存访问性能
int init_buf(uint64_t size, int node, int** alloc_ptr) {
    int *ptr;
    unsigned long page_size;
    uint64_t page_cnt;
    uint64_t idx;
    if ((ptr = (int *)numa_alloc_onnode(size, node)) == NULL) {
        fprintf(stderr,"ERROR: numa_alloc_onnode\n");
        return -1;
    }
    page_size = (unsigned long)getpagesize();
    page_cnt = (size / page_size);

    for (uint64_t i = 0; i < page_cnt; i++) {
        char* page_ptr = (char*)ptr + i * page_size;  // 计算页面起始地址
        *(int*)page_ptr = 0;                          // 访问页面的第一个 int
    }
    *alloc_ptr = ptr;
    return 0;
}

int calculatePercent(int* record_array, int array_size, int totalSamples, double percent) {
    // 计算P99位置（向上取整）
    double percentPosition = totalSamples * percent;
    
    // 从左到右扫描，累加计数
    int cumulativeCount = 0;
    for (int i = 0; i < array_size; ++i) {
        cumulativeCount += record_array[i];
        if (cumulativeCount >= percentPosition) {
            return i;  // 找到percent值
        }
    }
    
    // 处理边界情况（理论上不会到达这里）
    return array_size - 1;
}