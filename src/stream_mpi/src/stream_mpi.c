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


# define _XOPEN_SOURCE 600

# include <stdio.h>
# include <stdlib.h>
# include <unistd.h>
# include <math.h>
# include <float.h>
# include <string.h>
# include <limits.h>
# include <sys/time.h>
// # include <mpi.h>
# include <stdbool.h>
# include <stdint.h>
# include "utils_seq.h"
# include "utils_seq_ntst.h"
# include "utils_seq_clwb.h"
# include "utils_seq_flush.h"
# include "utils_seq_flushopt.h"
# include "utils_rand.h"
# include "utils_stride.h"
# include "utils_instr.h"
/*-----------------------------------------------------------------------
 * The benchmark is based on the modified STREAM benchmark
 * (original STREAM benchmark: http://www.cs.virginia.edu/stream/).
 * Contrary to the original STREAM benchmark, it contains only the Copy kernel
 * while the specific kernel functions for different RD ratios are coded
 * in x86 assembly, using AVX instructions and non-temporal stores
 * (defined in utils.c file).
 * Also, the content of the arrays at the end is not checked.
 * We kept most of the comments from the original STREAM code.
 *
 * INSTRUCTIONS:
 *
 *	1) Benchmark requires different amounts of memory to run on different
 *     systems, depending on both the system cache size(s) and the
 *     granularity of the system timer.
 *     You should adjust the value of 'STREAM_ARRAY_SIZE' (below)
 *     to meet *both* of the following criteria:
 *       (a) Each array must be at least 4 times the size of the
 *           available cache memory. In practice, the minimum array size
 *           is about 3.8 times the cache size.
 *           Example 1: One Xeon E3 with 8 MB L3 cache
 *               STREAM_ARRAY_SIZE should be >= 4 million, giving
 *               an array size of 30.5 MB and a total memory requirement
 *               of 91.5 MB.
 *           Example 2: Two Xeon E5's with 20 MB L3 cache each (using OpenMP)
 *               STREAM_ARRAY_SIZE should be >= 20 million, giving
 *               an array size of 153 MB and a total memory requirement
 *               of 458 MB.
 *       (b) The size should be large enough so that the 'timing calibration'
 *           output by the program is at least 20 clock-ticks.
 *           Example: most versions of Windows have a 10 millisecond timer
 *               granularity.  20 "ticks" at 10 ms/tic is 200 milliseconds.
 *               If the chip is capable of 10 GB/s, it moves 2 GB in 200 msec.
 *               This means the each array must be at least 1 GB, or 128M elements.
 *
 *      Version 5.10 increases the default array size from 2 million
 *          elements to 10 million elements in response to the increasing
 *          size of L3 caches.  The new default size is large enough for caches
 *          up to 20 MB.
 *      Version 5.10 changes the loop index variables from "register int"
 *          to "ssize_t", which allows array indices >2^32 (4 billion)
 *          on properly configured 64-bit systems.  Additional compiler options
 *          (such as "-mcmodel=medium") may be required for large memory runs.
 *
 *      Array size can be set at compile time without modifying the source
 *          code for the (many) compilers that support preprocessor definitions
 *          on the compile line.  E.g.,
 *                icc -O -DSTREAM_ARRAY_SIZE=100000000 stream_mpi.c -o stream_mpi.100M
 *          will override the default size of 80M with a new size of 100M elements
 *          per array.
 */

// 640000000
// 52428800=400MB
#ifndef STREAM_ARRAY_SIZE
#   define STREAM_ARRAY_SIZE	26214400
#endif

# define HLINE "-------------------------------------------------------------\n"

# ifndef MIN
    # define MIN(x,y) ((x)<(y)?(x):(y))
# endif
# ifndef MAX
    # define MAX(x,y) ((x)>(y)?(x):(y))
# endif

#ifndef STREAM_TYPE
    #define STREAM_TYPE double
#endif

#ifndef ARRAY_ALIGNMENT
    #define ARRAY_ALIGNMENT 64
#endif


enum ACCESS_MODE {
    SEQ,
    PSEUDO_RAND,
    FULLY_RAND,
    STRIDE
};


// Some compilers require an extra keyword to recognize the "restrict" qualifier.
double * __restrict a, * __restrict b;
ssize_t array_elements, array_bytes;

char *usage = "\n[-r <read_ratio>]\n"
              "[-p <pause>]\n"
              "[-m <access mode>, where 0,1,2,3 correspond to 'seq', 'pseudo_rand', 'fully_rand', 'stride' repectively]\n"
              "[-w <write mode>,where 0,1,2 correspond to 'store', 'nt-store', 'store+clwb' respectively]\n"
              "[-n <random access range of rand access mode>]\n"
              "[-s <stride length of stride access mode>]\n"
              "[-b <block size(B), represents the granularity of a single access in random and stride modes>]\n";

void (*STREAM_copy_rw)(double *a_array, double *b_array,
                         ssize_t *array_size, int *pause) = NULL;

// void (*STREAM_rand_copy_rw)(double *a_array, double *b_array,
//                         ssize_t *array_size, int *rd_percentage, int *pause, int *rand_range) = NULL;

void* (*STREAM_fullyrand_copy_rw)(ssize_t *array_size, int *rd_percentage, int *pause, int *rand_range, enum WRITE_MODE write_type, int access_size) = NULL;

void* (*STREAM_stride_copy_rw)(ssize_t *array_size, int *rd_percentage, int *pause, int *stride_length, enum WRITE_MODE write_type, int access_size) = NULL;

void* (*STREAM_pseudorand_copy_rw)(ssize_t *array_size, int *rd_percentage, int *pause, int *rand_range, enum WRITE_MODE write_type, int access_size) = NULL;
#ifdef _OPENMP
    extern int omp_get_num_threads();
#endif

int main(int argc, char *argv[])
{
    int k, rd_percentage = 50, opt;
    ssize_t j;
    int pause = 0;
    enum ACCESS_MODE access_mode=SEQ;
    enum WRITE_MODE write_mode=STORE;
    int rand_range = 6400;     //default
    int stride_length = 128;   //default
    int access_size=64;        //default
    // Command line parsing
    while (( opt = getopt(argc, argv, "r:p:m:w:n:s:b:")) != -1)
    {
        switch(opt)
        {
            case 'r':
                rd_percentage = atoi(optarg);
                if (rd_percentage < 0 || rd_percentage > 100 || rd_percentage % 2 == 1)
                {
                    printf("ERROR: RD ratio has to be even number between 0 and 100.\n");
                    exit(-1);
                }
                break;
            case 'p':
                pause = atoi(optarg);
                if (pause < 0)
                {
                    printf("ERROR: Pause has to be a non-negative number.\n");
                    exit(-1);
                }
                break;
            case 'm':
                access_mode = atoi(optarg);
                if (access_mode<0 || access_mode>3)
                {
                    printf("Warning: Access mode invalid, use the default seq mode\n");
                    access_mode=SEQ;
                }
                break;
            case 'w':
                write_mode = atoi(optarg);
                if (write_mode<0 || write_mode>4)
                {
                    printf("Warning: Write mode invalid, use the default store mode\n");
                }
                break;
            case 'n':
                rand_range = atoi(optarg);
                if (rand_range % ARRAY_ALIGNMENT != 0)
                {
                    printf("Error: rand range has to be a multiple of 64\n");
                    exit(-1);
                }
                if (rand_range < ARRAY_ALIGNMENT * 100)
                {
                    printf("Warning: rand_range should be greater than 6400 for delicate control of read/write ratios");
                }
                break;
            case 's':
                stride_length = atoi(optarg);
                if (stride_length % ARRAY_ALIGNMENT != 0)
                {
                    printf("Error: stride length has to be a multiple of 64\n");
                    exit(-1);
                }
                if (stride_length < 64)
                {
                    printf("Warning: rand_range should be greater than 64, to avoid data overlap\n");
                }
                break;
            case 'b':
                access_size = atoi(optarg);
                if (access_size % ARRAY_ALIGNMENT != 0)
                {
                    printf("Error: access size has to be a multiple of 64\n");
                    exit(-1);
                }
                break;
            // default:
            //     // if (myrank == 0)
            //     printf("default\n");
            //     print_usage(argv, usage);
            //     // MPI_Finalize();
            //     exit(-1);
        }
    }

    if (optind < argc)
    {
        // if (myrank == 0)
        print_usage(argv, usage);
        // MPI_Finalize();
        exit(-1);
    }

    // End of command line partsing

    // Assigning the right asm function based on the RD ratio
    if (access_mode==SEQ)
    {
        if (write_mode==STORE)
        {
            switch(rd_percentage)
            {
                case 0:
                    STREAM_copy_rw = &STREAM_copy_0;
                    break;
                case 2:
                    STREAM_copy_rw = &STREAM_copy_2;
                    break;
                case 4:
                    STREAM_copy_rw = &STREAM_copy_4;
                    break;
                case 6:
                    STREAM_copy_rw = &STREAM_copy_6;
                    break;
                case 8:
                    STREAM_copy_rw = &STREAM_copy_8;
                    break;
                case 10:
                    STREAM_copy_rw = &STREAM_copy_10;
                    break;
                case 12:
                    STREAM_copy_rw = &STREAM_copy_12;
                    break;
                case 14:
                    STREAM_copy_rw = &STREAM_copy_14;
                    break;
                case 16:
                    STREAM_copy_rw = &STREAM_copy_16;
                    break;
                case 18:
                    STREAM_copy_rw = &STREAM_copy_18;
                    break;
                case 20:
                    STREAM_copy_rw = &STREAM_copy_20;
                    break;
                case 22:
                    STREAM_copy_rw = &STREAM_copy_22;
                    break;
                case 24:
                    STREAM_copy_rw = &STREAM_copy_24;
                    break;
                case 26:
                    STREAM_copy_rw = &STREAM_copy_26;
                    break;
                case 28:
                    STREAM_copy_rw = &STREAM_copy_28;
                    break;
                case 30:
                    STREAM_copy_rw = &STREAM_copy_30;
                    break;
                case 32:
                    STREAM_copy_rw = &STREAM_copy_32;
                    break;
                case 34:
                    STREAM_copy_rw = &STREAM_copy_34;
                    break;
                case 36:
                    STREAM_copy_rw = &STREAM_copy_36;
                    break;
                case 38:
                    STREAM_copy_rw = &STREAM_copy_38;
                    break;
                case 40:
                    STREAM_copy_rw = &STREAM_copy_40;
                    break;
                case 42:
                    STREAM_copy_rw = &STREAM_copy_42;
                    break;
                case 44:
                    STREAM_copy_rw = &STREAM_copy_44;
                    break;
                case 46:
                    STREAM_copy_rw = &STREAM_copy_46;
                    break;
                case 48:
                    STREAM_copy_rw = &STREAM_copy_48;
                    break;
                case 50:
                    STREAM_copy_rw = &STREAM_copy_50;
                    break;
                case 52:
                    STREAM_copy_rw = &STREAM_copy_52;
                    break;
                case 54:
                    STREAM_copy_rw = &STREAM_copy_54;
                    break;
                case 56:
                    STREAM_copy_rw = &STREAM_copy_56;
                    break;
                case 58:
                    STREAM_copy_rw = &STREAM_copy_58;
                    break;
                case 60:
                    STREAM_copy_rw = &STREAM_copy_60;
                    break;
                case 62:
                    STREAM_copy_rw = &STREAM_copy_62;
                    break;
                case 64:
                    STREAM_copy_rw = &STREAM_copy_64;
                    break;
                case 66:
                    STREAM_copy_rw = &STREAM_copy_66;
                    break;
                case 68:
                    STREAM_copy_rw = &STREAM_copy_68;
                    break;
                case 70:
                    STREAM_copy_rw = &STREAM_copy_70;
                    break;
                case 72:
                    STREAM_copy_rw = &STREAM_copy_72;
                    break;
                case 74:
                    STREAM_copy_rw = &STREAM_copy_74;
                    break;
                case 76:
                    STREAM_copy_rw = &STREAM_copy_76;
                    break;
                case 78:
                    STREAM_copy_rw = &STREAM_copy_78;
                    break;
                case 80:
                    STREAM_copy_rw = &STREAM_copy_80;
                    break;
                case 82:
                    STREAM_copy_rw = &STREAM_copy_82;
                    break;
                case 84:
                    STREAM_copy_rw = &STREAM_copy_84;
                    break;
                case 86:
                    STREAM_copy_rw = &STREAM_copy_86;
                    break;
                case 88:
                    STREAM_copy_rw = &STREAM_copy_88;
                    break;
                case 90:
                    STREAM_copy_rw = &STREAM_copy_90;
                    break;
                case 92:
                    STREAM_copy_rw = &STREAM_copy_92;
                    break;
                case 94:
                    STREAM_copy_rw = &STREAM_copy_94;
                    break;
                case 96:
                    STREAM_copy_rw = &STREAM_copy_96;
                    break;
                case 98:
                    STREAM_copy_rw = &STREAM_copy_98;
                    break;
                case 100:
                    STREAM_copy_rw = &STREAM_copy_100;
                    break;
                default:
                    STREAM_copy_rw = &STREAM_copy_50;
            }
        }
        else if (write_mode==NT_STORE)
        {
            switch(rd_percentage)
            {
                case 0:
                    STREAM_copy_rw = &STREAM_copy_0_ntst;
                    break;
                case 2:
                    STREAM_copy_rw = &STREAM_copy_2_ntst;
                    break;
                case 4:
                    STREAM_copy_rw = &STREAM_copy_4_ntst;
                    break;
                case 6:
                    STREAM_copy_rw = &STREAM_copy_6_ntst;
                    break;
                case 8:
                    STREAM_copy_rw = &STREAM_copy_8_ntst;
                    break;
                case 10:
                    STREAM_copy_rw = &STREAM_copy_10_ntst;
                    break;
                case 12:
                    STREAM_copy_rw = &STREAM_copy_12_ntst;
                    break;
                case 14:
                    STREAM_copy_rw = &STREAM_copy_14_ntst;
                    break;
                case 16:
                    STREAM_copy_rw = &STREAM_copy_16_ntst;
                    break;
                case 18:
                    STREAM_copy_rw = &STREAM_copy_18_ntst;
                    break;
                case 20:
                    STREAM_copy_rw = &STREAM_copy_20_ntst;
                    break;
                case 22:
                    STREAM_copy_rw = &STREAM_copy_22_ntst;
                    break;
                case 24:
                    STREAM_copy_rw = &STREAM_copy_24_ntst;
                    break;
                case 26:
                    STREAM_copy_rw = &STREAM_copy_26_ntst;
                    break;
                case 28:
                    STREAM_copy_rw = &STREAM_copy_28_ntst;
                    break;
                case 30:
                    STREAM_copy_rw = &STREAM_copy_30_ntst;
                    break;
                case 32:
                    STREAM_copy_rw = &STREAM_copy_32_ntst;
                    break;
                case 34:
                    STREAM_copy_rw = &STREAM_copy_34_ntst;
                    break;
                case 36:
                    STREAM_copy_rw = &STREAM_copy_36_ntst;
                    break;
                case 38:
                    STREAM_copy_rw = &STREAM_copy_38_ntst;
                    break;
                case 40:
                    STREAM_copy_rw = &STREAM_copy_40_ntst;
                    break;
                case 42:
                    STREAM_copy_rw = &STREAM_copy_42_ntst;
                    break;
                case 44:
                    STREAM_copy_rw = &STREAM_copy_44_ntst;
                    break;
                case 46:
                    STREAM_copy_rw = &STREAM_copy_46_ntst;
                    break;
                case 48:
                    STREAM_copy_rw = &STREAM_copy_48_ntst;
                    break;
                case 50:
                    STREAM_copy_rw = &STREAM_copy_50_ntst;
                    break;
                case 52:
                    STREAM_copy_rw = &STREAM_copy_52_ntst;
                    break;
                case 54:
                    STREAM_copy_rw = &STREAM_copy_54_ntst;
                    break;
                case 56:
                    STREAM_copy_rw = &STREAM_copy_56_ntst;
                    break;
                case 58:
                    STREAM_copy_rw = &STREAM_copy_58_ntst;
                    break;
                case 60:
                    STREAM_copy_rw = &STREAM_copy_60_ntst;
                    break;
                case 62:
                    STREAM_copy_rw = &STREAM_copy_62_ntst;
                    break;
                case 64:
                    STREAM_copy_rw = &STREAM_copy_64_ntst;
                    break;
                case 66:
                    STREAM_copy_rw = &STREAM_copy_66_ntst;
                    break;
                case 68:
                    STREAM_copy_rw = &STREAM_copy_68_ntst;
                    break;
                case 70:
                    STREAM_copy_rw = &STREAM_copy_70_ntst;
                    break;
                case 72:
                    STREAM_copy_rw = &STREAM_copy_72_ntst;
                    break;
                case 74:
                    STREAM_copy_rw = &STREAM_copy_74_ntst;
                    break;
                case 76:
                    STREAM_copy_rw = &STREAM_copy_76_ntst;
                    break;
                case 78:
                    STREAM_copy_rw = &STREAM_copy_78_ntst;
                    break;
                case 80:
                    STREAM_copy_rw = &STREAM_copy_80_ntst;
                    break;
                case 82:
                    STREAM_copy_rw = &STREAM_copy_82_ntst;
                    break;
                case 84:
                    STREAM_copy_rw = &STREAM_copy_84_ntst;
                    break;
                case 86:
                    STREAM_copy_rw = &STREAM_copy_86_ntst;
                    break;
                case 88:
                    STREAM_copy_rw = &STREAM_copy_88_ntst;
                    break;
                case 90:
                    STREAM_copy_rw = &STREAM_copy_90_ntst;
                    break;
                case 92:
                    STREAM_copy_rw = &STREAM_copy_92_ntst;
                    break;
                case 94:
                    STREAM_copy_rw = &STREAM_copy_94_ntst;
                    break;
                case 96:
                    STREAM_copy_rw = &STREAM_copy_96_ntst;
                    break;
                case 98:
                    STREAM_copy_rw = &STREAM_copy_98_ntst;
                    break;
                case 100:
                    STREAM_copy_rw = &STREAM_copy_100_ntst;
                    break;
                default:
                    STREAM_copy_rw = &STREAM_copy_50_ntst;
            }
        }
        else if (write_mode==STORE_CLWB)
        {
            switch(rd_percentage)
            {
                case 0:
                    STREAM_copy_rw = &STREAM_copy_0_clwb;
                    break;
                case 2:
                    STREAM_copy_rw = &STREAM_copy_2_clwb;
                    break;
                case 4:
                    STREAM_copy_rw = &STREAM_copy_4_clwb;
                    break;
                case 6:
                    STREAM_copy_rw = &STREAM_copy_6_clwb;
                    break;
                case 8:
                    STREAM_copy_rw = &STREAM_copy_8_clwb;
                    break;
                case 10:
                    STREAM_copy_rw = &STREAM_copy_10_clwb;
                    break;
                case 12:
                    STREAM_copy_rw = &STREAM_copy_12_clwb;
                    break;
                case 14:
                    STREAM_copy_rw = &STREAM_copy_14_clwb;
                    break;
                case 16:
                    STREAM_copy_rw = &STREAM_copy_16_clwb;
                    break;
                case 18:
                    STREAM_copy_rw = &STREAM_copy_18_clwb;
                    break;
                case 20:
                    STREAM_copy_rw = &STREAM_copy_20_clwb;
                    break;
                case 22:
                    STREAM_copy_rw = &STREAM_copy_22_clwb;
                    break;
                case 24:
                    STREAM_copy_rw = &STREAM_copy_24_clwb;
                    break;
                case 26:
                    STREAM_copy_rw = &STREAM_copy_26_clwb;
                    break;
                case 28:
                    STREAM_copy_rw = &STREAM_copy_28_clwb;
                    break;
                case 30:
                    STREAM_copy_rw = &STREAM_copy_30_clwb;
                    break;
                case 32:
                    STREAM_copy_rw = &STREAM_copy_32_clwb;
                    break;
                case 34:
                    STREAM_copy_rw = &STREAM_copy_34_clwb;
                    break;
                case 36:
                    STREAM_copy_rw = &STREAM_copy_36_clwb;
                    break;
                case 38:
                    STREAM_copy_rw = &STREAM_copy_38_clwb;
                    break;
                case 40:
                    STREAM_copy_rw = &STREAM_copy_40_clwb;
                    break;
                case 42:
                    STREAM_copy_rw = &STREAM_copy_42_clwb;
                    break;
                case 44:
                    STREAM_copy_rw = &STREAM_copy_44_clwb;
                    break;
                case 46:
                    STREAM_copy_rw = &STREAM_copy_46_clwb;
                    break;
                case 48:
                    STREAM_copy_rw = &STREAM_copy_48_clwb;
                    break;
                case 50:
                    STREAM_copy_rw = &STREAM_copy_50_clwb;
                    break;
                case 52:
                    STREAM_copy_rw = &STREAM_copy_52_clwb;
                    break;
                case 54:
                    STREAM_copy_rw = &STREAM_copy_54_clwb;
                    break;
                case 56:
                    STREAM_copy_rw = &STREAM_copy_56_clwb;
                    break;
                case 58:
                    STREAM_copy_rw = &STREAM_copy_58_clwb;
                    break;
                case 60:
                    STREAM_copy_rw = &STREAM_copy_60_clwb;
                    break;
                case 62:
                    STREAM_copy_rw = &STREAM_copy_62_clwb;
                    break;
                case 64:
                    STREAM_copy_rw = &STREAM_copy_64_clwb;
                    break;
                case 66:
                    STREAM_copy_rw = &STREAM_copy_66_clwb;
                    break;
                case 68:
                    STREAM_copy_rw = &STREAM_copy_68_clwb;
                    break;
                case 70:
                    STREAM_copy_rw = &STREAM_copy_70_clwb;
                    break;
                case 72:
                    STREAM_copy_rw = &STREAM_copy_72_clwb;
                    break;
                case 74:
                    STREAM_copy_rw = &STREAM_copy_74_clwb;
                    break;
                case 76:
                    STREAM_copy_rw = &STREAM_copy_76_clwb;
                    break;
                case 78:
                    STREAM_copy_rw = &STREAM_copy_78_clwb;
                    break;
                case 80:
                    STREAM_copy_rw = &STREAM_copy_80_clwb;
                    break;
                case 82:
                    STREAM_copy_rw = &STREAM_copy_82_clwb;
                    break;
                case 84:
                    STREAM_copy_rw = &STREAM_copy_84_clwb;
                    break;
                case 86:
                    STREAM_copy_rw = &STREAM_copy_86_clwb;
                    break;
                case 88:
                    STREAM_copy_rw = &STREAM_copy_88_clwb;
                    break;
                case 90:
                    STREAM_copy_rw = &STREAM_copy_90_clwb;
                    break;
                case 92:
                    STREAM_copy_rw = &STREAM_copy_92_clwb;
                    break;
                case 94:
                    STREAM_copy_rw = &STREAM_copy_94_clwb;
                    break;
                case 96:
                    STREAM_copy_rw = &STREAM_copy_96_clwb;
                    break;
                case 98:
                    STREAM_copy_rw = &STREAM_copy_98_clwb;
                    break;
                case 100:
                    STREAM_copy_rw = &STREAM_copy_100_clwb;
                    break;
                default:
                    STREAM_copy_rw = &STREAM_copy_50_clwb;
            }
        }
        else if (write_mode==STORE_FLUSH)
        {
            switch(rd_percentage)
            {
                case 0:
                    STREAM_copy_rw = &STREAM_copy_0_flush;
                    break;
                case 2:
                    STREAM_copy_rw = &STREAM_copy_2_flush;
                    break;
                case 4:
                    STREAM_copy_rw = &STREAM_copy_4_flush;
                    break;
                case 6:
                    STREAM_copy_rw = &STREAM_copy_6_flush;
                    break;
                case 8:
                    STREAM_copy_rw = &STREAM_copy_8_flush;
                    break;
                case 10:
                    STREAM_copy_rw = &STREAM_copy_10_flush;
                    break;
                case 12:
                    STREAM_copy_rw = &STREAM_copy_12_flush;
                    break;
                case 14:
                    STREAM_copy_rw = &STREAM_copy_14_flush;
                    break;
                case 16:
                    STREAM_copy_rw = &STREAM_copy_16_flush;
                    break;
                case 18:
                    STREAM_copy_rw = &STREAM_copy_18_flush;
                    break;
                case 20:
                    STREAM_copy_rw = &STREAM_copy_20_flush;
                    break;
                case 22:
                    STREAM_copy_rw = &STREAM_copy_22_flush;
                    break;
                case 24:
                    STREAM_copy_rw = &STREAM_copy_24_flush;
                    break;
                case 26:
                    STREAM_copy_rw = &STREAM_copy_26_flush;
                    break;
                case 28:
                    STREAM_copy_rw = &STREAM_copy_28_flush;
                    break;
                case 30:
                    STREAM_copy_rw = &STREAM_copy_30_flush;
                    break;
                case 32:
                    STREAM_copy_rw = &STREAM_copy_32_flush;
                    break;
                case 34:
                    STREAM_copy_rw = &STREAM_copy_34_flush;
                    break;
                case 36:
                    STREAM_copy_rw = &STREAM_copy_36_flush;
                    break;
                case 38:
                    STREAM_copy_rw = &STREAM_copy_38_flush;
                    break;
                case 40:
                    STREAM_copy_rw = &STREAM_copy_40_flush;
                    break;
                case 42:
                    STREAM_copy_rw = &STREAM_copy_42_flush;
                    break;
                case 44:
                    STREAM_copy_rw = &STREAM_copy_44_flush;
                    break;
                case 46:
                    STREAM_copy_rw = &STREAM_copy_46_flush;
                    break;
                case 48:
                    STREAM_copy_rw = &STREAM_copy_48_flush;
                    break;
                case 50:
                    STREAM_copy_rw = &STREAM_copy_50_flush;
                    break;
                case 52:
                    STREAM_copy_rw = &STREAM_copy_52_flush;
                    break;
                case 54:
                    STREAM_copy_rw = &STREAM_copy_54_flush;
                    break;
                case 56:
                    STREAM_copy_rw = &STREAM_copy_56_flush;
                    break;
                case 58:
                    STREAM_copy_rw = &STREAM_copy_58_flush;
                    break;
                case 60:
                    STREAM_copy_rw = &STREAM_copy_60_flush;
                    break;
                case 62:
                    STREAM_copy_rw = &STREAM_copy_62_flush;
                    break;
                case 64:
                    STREAM_copy_rw = &STREAM_copy_64_flush;
                    break;
                case 66:
                    STREAM_copy_rw = &STREAM_copy_66_flush;
                    break;
                case 68:
                    STREAM_copy_rw = &STREAM_copy_68_flush;
                    break;
                case 70:
                    STREAM_copy_rw = &STREAM_copy_70_flush;
                    break;
                case 72:
                    STREAM_copy_rw = &STREAM_copy_72_flush;
                    break;
                case 74:
                    STREAM_copy_rw = &STREAM_copy_74_flush;
                    break;
                case 76:
                    STREAM_copy_rw = &STREAM_copy_76_flush;
                    break;
                case 78:
                    STREAM_copy_rw = &STREAM_copy_78_flush;
                    break;
                case 80:
                    STREAM_copy_rw = &STREAM_copy_80_flush;
                    break;
                case 82:
                    STREAM_copy_rw = &STREAM_copy_82_flush;
                    break;
                case 84:
                    STREAM_copy_rw = &STREAM_copy_84_flush;
                    break;
                case 86:
                    STREAM_copy_rw = &STREAM_copy_86_flush;
                    break;
                case 88:
                    STREAM_copy_rw = &STREAM_copy_88_flush;
                    break;
                case 90:
                    STREAM_copy_rw = &STREAM_copy_90_flush;
                    break;
                case 92:
                    STREAM_copy_rw = &STREAM_copy_92_flush;
                    break;
                case 94:
                    STREAM_copy_rw = &STREAM_copy_94_flush;
                    break;
                case 96:
                    STREAM_copy_rw = &STREAM_copy_96_flush;
                    break;
                case 98:
                    STREAM_copy_rw = &STREAM_copy_98_flush;
                    break;
                case 100:
                    STREAM_copy_rw = &STREAM_copy_100_flush;
                    break;
                default:
                    STREAM_copy_rw = &STREAM_copy_50_flush;
            }
        }
        else if (write_mode==STORE_FLUSHOPT)
        {
            switch(rd_percentage)
            {
                case 0:
                    STREAM_copy_rw = &STREAM_copy_0_flushopt;
                    break;
                case 2:
                    STREAM_copy_rw = &STREAM_copy_2_flushopt;
                    break;
                case 4:
                    STREAM_copy_rw = &STREAM_copy_4_flushopt;
                    break;
                case 6:
                    STREAM_copy_rw = &STREAM_copy_6_flushopt;
                    break;
                case 8:
                    STREAM_copy_rw = &STREAM_copy_8_flushopt;
                    break;
                case 10:
                    STREAM_copy_rw = &STREAM_copy_10_flushopt;
                    break;
                case 12:
                    STREAM_copy_rw = &STREAM_copy_12_flushopt;
                    break;
                case 14:
                    STREAM_copy_rw = &STREAM_copy_14_flushopt;
                    break;
                case 16:
                    STREAM_copy_rw = &STREAM_copy_16_flushopt;
                    break;
                case 18:
                    STREAM_copy_rw = &STREAM_copy_18_flushopt;
                    break;
                case 20:
                    STREAM_copy_rw = &STREAM_copy_20_flushopt;
                    break;
                case 22:
                    STREAM_copy_rw = &STREAM_copy_22_flushopt;
                    break;
                case 24:
                    STREAM_copy_rw = &STREAM_copy_24_flushopt;
                    break;
                case 26:
                    STREAM_copy_rw = &STREAM_copy_26_flushopt;
                    break;
                case 28:
                    STREAM_copy_rw = &STREAM_copy_28_flushopt;
                    break;
                case 30:
                    STREAM_copy_rw = &STREAM_copy_30_flushopt;
                    break;
                case 32:
                    STREAM_copy_rw = &STREAM_copy_32_flushopt;
                    break;
                case 34:
                    STREAM_copy_rw = &STREAM_copy_34_flushopt;
                    break;
                case 36:
                    STREAM_copy_rw = &STREAM_copy_36_flushopt;
                    break;
                case 38:
                    STREAM_copy_rw = &STREAM_copy_38_flushopt;
                    break;
                case 40:
                    STREAM_copy_rw = &STREAM_copy_40_flushopt;
                    break;
                case 42:
                    STREAM_copy_rw = &STREAM_copy_42_flushopt;
                    break;
                case 44:
                    STREAM_copy_rw = &STREAM_copy_44_flushopt;
                    break;
                case 46:
                    STREAM_copy_rw = &STREAM_copy_46_flushopt;
                    break;
                case 48:
                    STREAM_copy_rw = &STREAM_copy_48_flushopt;
                    break;
                case 50:
                    STREAM_copy_rw = &STREAM_copy_50_flushopt;
                    break;
                case 52:
                    STREAM_copy_rw = &STREAM_copy_52_flushopt;
                    break;
                case 54:
                    STREAM_copy_rw = &STREAM_copy_54_flushopt;
                    break;
                case 56:
                    STREAM_copy_rw = &STREAM_copy_56_flushopt;
                    break;
                case 58:
                    STREAM_copy_rw = &STREAM_copy_58_flushopt;
                    break;
                case 60:
                    STREAM_copy_rw = &STREAM_copy_60_flushopt;
                    break;
                case 62:
                    STREAM_copy_rw = &STREAM_copy_62_flushopt;
                    break;
                case 64:
                    STREAM_copy_rw = &STREAM_copy_64_flushopt;
                    break;
                case 66:
                    STREAM_copy_rw = &STREAM_copy_66_flushopt;
                    break;
                case 68:
                    STREAM_copy_rw = &STREAM_copy_68_flushopt;
                    break;
                case 70:
                    STREAM_copy_rw = &STREAM_copy_70_flushopt;
                    break;
                case 72:
                    STREAM_copy_rw = &STREAM_copy_72_flushopt;
                    break;
                case 74:
                    STREAM_copy_rw = &STREAM_copy_74_flushopt;
                    break;
                case 76:
                    STREAM_copy_rw = &STREAM_copy_76_flushopt;
                    break;
                case 78:
                    STREAM_copy_rw = &STREAM_copy_78_flushopt;
                    break;
                case 80:
                    STREAM_copy_rw = &STREAM_copy_80_flushopt;
                    break;
                case 82:
                    STREAM_copy_rw = &STREAM_copy_82_flushopt;
                    break;
                case 84:
                    STREAM_copy_rw = &STREAM_copy_84_flushopt;
                    break;
                case 86:
                    STREAM_copy_rw = &STREAM_copy_86_flushopt;
                    break;
                case 88:
                    STREAM_copy_rw = &STREAM_copy_88_flushopt;
                    break;
                case 90:
                    STREAM_copy_rw = &STREAM_copy_90_flushopt;
                    break;
                case 92:
                    STREAM_copy_rw = &STREAM_copy_92_flushopt;
                    break;
                case 94:
                    STREAM_copy_rw = &STREAM_copy_94_flushopt;
                    break;
                case 96:
                    STREAM_copy_rw = &STREAM_copy_96_flushopt;
                    break;
                case 98:
                    STREAM_copy_rw = &STREAM_copy_98_flushopt;
                    break;
                case 100:
                    STREAM_copy_rw = &STREAM_copy_100_flushopt;
                    break;
                default:
                    STREAM_copy_rw = &STREAM_copy_50_flushopt;
            }
        }
        
    } else 
    {
        STREAM_fullyrand_copy_rw = &STREAM_fullyrand_copy;
        STREAM_pseudorand_copy_rw = &STREAM_pseudorand_copy;
        STREAM_stride_copy_rw = &STREAM_stride_copy;
    }


    /* --- distribute requested storage across MPI ranks --- */
    array_elements = STREAM_ARRAY_SIZE;              // don't worry about rounding vs truncation
    // array_alignment = 64;                                       // Can be modified -- provides partial support for adjusting relative alignment

    // Dynamically allocate the three arrays using "posix_memalign()"
    printf("array_elements: %ld\n", array_elements);

    array_bytes = array_elements * sizeof(STREAM_TYPE) + MAX(rand_range*2, 100*(stride_length+1)*access_size);       // extra bytes to invoid overflow
    k = posix_memalign((void **)&a, ARRAY_ALIGNMENT, array_bytes);
    if (k != 0)
    {
        // printf("Rank %d: Allocation of array a failed, return code is %d\n",myrank,k);
        // MPI_Abort(MPI_COMM_WORLD, 2);
        exit(1);
    }
    k = posix_memalign((void **)&b, ARRAY_ALIGNMENT, array_bytes); // just a dumb work around
    if (k != 0)
    {
        // printf("Rank %d: Allocation of array b failed, return code is %d\n",myrank,k);
        // MPI_Abort(MPI_COMM_WORLD, 2);
        exit(1);
    }

    /* --- SETUP --- initialize arrays --- */

#ifdef _OPENMP
    #pragma omp parallel for
#endif
    for (j=0; j<array_elements; j++)
    {
        a[j] = 1.0;
        b[j] = 2.0;
    }

    /*	--- MAIN LOOP --- repeat indefinitely --- */
    
    typedef void (*FuncPtr)();
    FuncPtr func;
    void* exec_mem;
    
    if (access_mode==PSEUDO_RAND)
        exec_mem =  STREAM_pseudorand_copy_rw(&array_elements, &rd_percentage, &pause, &rand_range, write_mode, access_size);   
    else if (access_mode==FULLY_RAND)
        exec_mem = STREAM_fullyrand_copy_rw(&array_elements, &rd_percentage, &pause, &rand_range, write_mode, access_size);
    else if (access_mode==STRIDE)
        exec_mem = STREAM_stride_copy_rw(&array_elements, &rd_percentage, &pause, &stride_length, write_mode, access_size);
    
    // FILE *file = fopen("code.bin", "wb");
    // if (file == NULL) {
    //     perror("无法打开文件\n");
    // }

    // // 将数组内容写入文件  10^6条 每个20字符
    // fwrite(exec_mem, sizeof(uint8_t), 120000, file);

    // // 关闭文件
    // fclose(file);
    // printf("file writed\n");


    func = (FuncPtr)exec_mem;
    printf("STREAM lunched successfully...\n");
    while (1)
    {
        // kernel : Copy
#ifdef _OPENMP
        #pragma omp parallel
#endif
        {
            if (access_mode==SEQ){
                STREAM_copy_rw(a, b, &array_elements, &pause);
            }
            else{
                asm volatile (
                    "mov %[a_array], %%r10;\n"   // a_array -> r10
                    "mov %[b_array], %%r11;\n"   // b_array -> r11
                    "mov $0, %%rbx;\n"           // 0 -> rbx
                    "mov %[array_elements], %%r12;\n"   // array_elements -> r12
                    : 
                    : [a_array]"r"(a),  [b_array]"r"(b), [array_elements]"r"(array_elements)
                    : "r10", "r11", "r12", "rbx");

                // run the instructions in code[]
                func();
            }
        }
    }


    free(a);
    free(b);
    // MPI_Finalize();
    return(0);
}

