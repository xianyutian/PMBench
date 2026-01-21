#!/usr/bin/env python3
################################################################################
# Copyright (c) 2023, Valéria S. Girelli
#                     Pouya Esmaili Dokht
#                     Mariana Carmin
#                     Petar Radojkovic
#                     Paul Carpenter
#                     Eduard Ayguade
#                     Contact: valeria.soldera [at] bsc [dot] es
# All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
#
#     * Redistributions of source code must retain the above copyright notice,
#       this list of conditions and the following disclaimer.
#
#     * Redistributions in binary form must reproduce the above copyright
#       notice, this list of conditions and the following disclaimer in the
#       documentation and/or other materials provided with the distribution.
#
#     * Neither the name of the copyright holder nor the names
#       of its contributors may be used to endorse or promote products
#       derived from this software without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
# ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
# WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
# DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
# FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
# DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
# SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
# CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
# OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGES.
################################################################################
import sys
import os
import os.path
import pandas as pd
import numpy as np
import toml
import calculator
import parse
import visualization

def main():
    argv = sys.argv
    if len(argv) < 2:
        print('usage ' + argv[0] + ' working_dir')
        exit()

    working_dir = os.path.abspath(argv[1])
    output_dir = os.path.join(working_dir, 'output/')

    with open(os.path.join(working_dir, 'config.sh')) as f:
        config = dict(x.rstrip().split("=", 1) for x in f)

    if config['PTRCHASE_OUTPUT_CDF'] != '"true"':
        print('Error: must have latency distribution arrays in output files')

    # process BW
    bw_parser = parse.Parser('bandwidth', os.path.join(working_dir, 'bw'), config)    
    df_bw_raw = bw_parser.process()
    df_bw_mean = calculator.MeanCalculator.calculate(df_bw_raw, 'bandwidth', config)
    bw_mean_list = df_bw_mean['bandwidth_mean']
    rw_list = df_bw_mean['rd_percentage']

    # process Lat
    lat_distribute_lists = []
    lat_input_dir = os.path.join(working_dir, 'lat')
    files = [f for f in os.listdir(lat_input_dir) if os.path.isfile(os.path.join(lat_input_dir, f))]
    files = sorted(files)

    array_length = int(config['LAT_MAX_BUCKET'].replace("\"",""))
    for fname in files:
        with open(os.path.join(lat_input_dir, fname), 'r') as f: #errors='ignore'
            lines = f.readlines()[0:array_length]
            latency_distribute = []
            for line in lines:
                latency_distribute.append(int(line.strip()))
            data_array = np.array(latency_distribute)
        lat_distribute_lists.append(latency_distribute)
    
    lat_distribute_array = np.array(lat_distribute_lists)  # two dimensional array
    print('rows of lat_distribute array', len(lat_distribute_array))
    print('columns of lat_distribute array', len(lat_distribute_array[0]))
    visualization.plot_cdf_rw(os.path.join(output_dir, 'latency-cdf.pdf'), rw_list, lat_distribute_array)

def find(s, el):
    for i in s.index:
        if s[i] == el: 
            return i
    return None

if __name__ == '__main__':
    main()

