#define _GNU_SOURCE
#include <stdio.h>
#include <time.h>
#include <x86intrin.h>
#include <unistd.h>

double measure_tsc_freq() {
    struct timespec start, end;
    unsigned long long tsc_start, tsc_end;
    
    // 获取起始时间和TSC
    clock_gettime(CLOCK_MONOTONIC, &start);
    tsc_start = __rdtsc();
    
    // 等待一段时间（例如100ms）
    usleep(100000);  // 100ms
    
    // 获取结束时间和TSC
    clock_gettime(CLOCK_MONOTONIC, &end);
    tsc_end = __rdtsc();
    
    // 计算经过的时间（秒）
    double elapsed = (end.tv_sec - start.tv_sec) + 
                    (end.tv_nsec - start.tv_nsec) / 1e9;
    
    // 计算TSC频率（Hz）
    return (tsc_end - tsc_start) / elapsed;
}

int main() {
    double freq = measure_tsc_freq();
    printf("Measured TSC frequency: %.2f MHz\n", freq / 1e6);
    printf("                      : %.2f GHz\n", freq / 1e9);
    return 0;
}