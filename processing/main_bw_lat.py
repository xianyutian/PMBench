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
import corrections
import parse
import utils
import visualization

def main():
    argv = sys.argv
    if len(argv) < 2:
        print('usage ' + argv[0] + ' working_dir')
        exit()

    working_dir = os.path.abspath(argv[1])
    print('workding_dir: ', working_dir)
    output_dir = os.path.join(working_dir, 'output/')

    with open(os.path.join(working_dir, 'config.sh')) as f:
        config = dict(x.rstrip().split("=", 1) for x in f)

    # process BW
    bw_parser = parse.Parser('bandwidth', os.path.join(working_dir, 'bw'), config)    
    df_bw_raw = bw_parser.process()

    df_bw_mean = calculator.MeanCalculator.calculate(df_bw_raw, 'bandwidth', config)

    # process LAT
    lat_parser = parse.Parser('latency', os.path.join(working_dir, 'lat'), config)
    df_lat_raw = lat_parser.process()

    # 避免太长 就先只展示avg和p99延迟
    df_lat_mean = calculator.MeanCalculator.calculate(df_lat_raw, ['avg_latency', 'p99_latency', 'p99_9_latency'], config)

    # merge BW and LAT dataframes
    df = df_bw_mean.merge(df_lat_mean)

    # The dataframe is split by read-write ratio to facilitate furher processing steps
    # The map translates rd_percentage to the corresponding dataframe (part of the original dataframe)
    dfs_rw = utils.split_dataframe_by_rd_percentage(df)

    dfs_rw_original=dfs_rw

    # 移出异常值
    # 遍历字典并更新每个df
    # for rw_ratio, df in dfs_rw.items():
    #     # 调用异常值处理函数
    #     cleaned_df = utils.remove_outliers(df)
    #     # 更新原字典中的DataFrame
    #     dfs_rw[rw_ratio] = cleaned_df

    # Smoothen the curves
    dfs_rw = corrections.smooth_curves(config, dfs_rw)

    # save the final dataframe
    df.to_csv(os.path.join(output_dir, 'bandwidth-latency.csv'), index=False)


    # visualization.final_curves(config, os.path.join(output_dir, 'bandwidth-latency.pdf'), dfs_rw, lat_column='avg_latency_mean', bw_column='bandwidth_mean')
    visualization.final_curves(config, output_dir, dfs_rw, lat_column='avg_latency_mean', bw_column='bandwidth_mean', tail_lat_column='p99_latency_mean')
    # visualization.final_curves(config, os.path.join(output_dir, 'bandwidth-latency.pdf'), dfs_rw, original_data_points=dfs_rw_original)

def find(s, el):
    for i in s.index:
        if s[i] == el: 
            return i
    return None

if __name__ == '__main__':
    main()

