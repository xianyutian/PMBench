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
# include <stdint.h>
# include <unistd.h>

void print_usage(char *argv[], char* usage);

void STREAM_copy_0_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_2_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_4_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_6_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_8_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_10_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_12_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_14_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_16_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_18_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_20_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_22_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_24_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_26_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_28_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_30_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_32_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_34_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_36_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_38_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_40_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_42_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_44_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_46_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_48_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_50_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_52_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_54_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_56_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_58_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_60_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_62_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_64_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_66_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_68_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_70_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_72_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_74_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_76_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_78_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_80_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_82_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_84_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_86_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_88_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_90_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_92_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_94_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_96_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_98_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
void STREAM_copy_100_ntst(double *a_array, double *b_array, ssize_t *array_size, int *pause);
