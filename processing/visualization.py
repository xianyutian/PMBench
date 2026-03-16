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
import os
import pandas as pd
import matplotlib
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
from mpl_toolkits.axes_grid1 import make_axes_locatable
import seaborn as sns
import numpy as np
from numpy import ones,vstack
from numpy.linalg import lstsq
from matplotlib.patches import FancyArrowPatch
import math
from scipy.signal import find_peaks
from metric_calculate import get_LLL_and_HLL
from matplotlib.ticker import FuncFormatter
# import plotly.tools as tls
# import plotly.graph_objects as go

fontSizeMess_title=35
fontSizeMess_label=25
fontSizeMess_colorbar=18

# Returns a color based on provided configuration and read-write ratio
# The configuration needs to contain the memory frequency as this is used for color palette selection
def calculate_color(rw, color='Blues'):
    cmap = matplotlib.cm.get_cmap(color)

    min = 0.2
    max = 1
    factor = (100.0 - 0.0)/(max-min) #convert 50-100 interval to min-max
    c = rw/factor + min

    return cmap(c)


# 由冷色调到暖色调
def calculate_color_two_parts(rw, color='coolwarm'):
    cmap = matplotlib.cm.get_cmap(color)

    min = 0
    max = 1
    factor = (100.0 - 0.0)/(max-min) #convert 50-100 interval to min-max
    c = rw/factor + min

    return cmap(c)


def calculate_color_bw(bw, max_bw):
    min_color = 0.2
    cmap = matplotlib.cm.get_cmap('Blues')
    normalized_bw = min_color + (1.0 - min_color) * (bw / max_bw)
    return cmap(normalized_bw)


def calculate_color_instruction(instruction):
    if instruction == 'load':
        color = 'red'
    elif instruction == 'store':
        color = 'orange'
    elif instruction == 'ntstore':
        color = 'blue'
    elif instruction == 'clwb':
        color = 'green'
    elif instruction == 'clflush':
        color = 'pink'
    elif instruction == 'clflushopt':
        color = 'purple'
    else:
        color = 'black'
    return color


def plot_limit_line(ax, color='Blues'):
    # I set the xlimit as the max_bw * 0.05 on the final_curves
    max_bw = ax.get_xlim()[1]*(1/1.05)
    ax.axvline(x=max_bw, color=calculate_color(75, color), linewidth=2, linestyle=':')
    # ax.text(x=max_bw, y=1850, s=f'Max. theoretical BW = {max_bw} GB/s', horizontalalignment='right')


def print_stream_values(ax, data_points, original_data_points_curve, config):

    x_points = []
    y_points = []
    rd_percentage_points = []
    name_list = ['stream', 'scale', 'add', 'triad']

    # print(data_points)

    # print(original_data_points_curve)

    rd_percentage_select=0

    i=0
    #  data points are (rd_percentege, bandwidth)
    for data_point in data_points:
        i= i + 1
        
        # if i==10000:
        #     break
        # print(i)
        # print(data_point)
        # print('rd_select', 'min_rd_', 'data[0]')
        # rd_percentage are in inceassing order
        for original_data_point_curve in original_data_points_curve:

            # max_rd_percentage = original_data_points_curve[original_data_point_curve]['rd_percentage_actual_mean'].max()
            min_rd_percentage = original_data_points_curve[original_data_point_curve]['rd_percentage_actual_mean'].mean()
            
            # print(rd_percentage_select, min_rd_percentage, data_point[0])

            if rd_percentage_select==0:
                rd_percentage_select = original_data_point_curve
            
            if 100*min_rd_percentage < data_point[0]:
                rd_percentage_select = original_data_point_curve


        finalBW=0
        finalLat=0
        rd_percentage_points.append(rd_percentage_select)
        # print('rd_percentage_select is : ', rd_percentage_select)
        # bw are in decreasing order
        for bw,lat in zip(original_data_points_curve[rd_percentage_select]['bandwidth_smooth'], original_data_points_curve[rd_percentage_select]['latency_smooth']):
            
            # print(data_point[1], bw, lat, finalBW, finalLat)

            if finalBW==0:
                finalBW = bw
                finalLat = lat/float(config['CPU_FREQ'])
            
            if bw > data_point[1]:
                finalBW = bw
                finalLat = lat/float(config['CPU_FREQ'])


        
        x_points.append(data_point[1])
        y_points.append(finalLat)
        ax.plot(data_point[1], finalLat, "x", color='black', markersize=20, label=name_list[i-1])
    
    print(x_points)
    print(y_points)
    print(rd_percentage_points)
    # print(x_points, y_points)
    # ax.plot(x_points, y_points, "x", color='black', markersize=20)

    # ax.text(x=x_points[0]+3, y=y_points[0]-30, s=f'Stream results: \nCopy kernel = {float(x_points[0])} \nTriad kernel = {float(x_points[1])} GB/s', horizontalalignment='left')
    ax.text(x=x_points[1]+7, y=y_points[1]-15 , s='Copy \nScale', horizontalalignment='left', fontsize=15)

    ax.text(x=x_points[2]+7, y=y_points[2]-15, s='Add \nTriad', horizontalalignment='left', fontsize=15)


def set_crossbar(fig):
    # 调整图形顶部空间
    fig.subplots_adjust(top=0.85)   # 主图在竖直方向上的占比

    # 定义颜色条位置和长度参数
    colorbar_length = 0.3  # 颜色条长度（占图形宽度的比例）
    colorbar_left = (1 - colorbar_length) / 2 + 0.02 # 居中计算
    colorbar_height = 0.03

    # 上部颜色条：平均延迟（蓝色系，从浅到深）
    cax_avg = fig.add_axes([colorbar_left, 0.86, colorbar_length, colorbar_height])
    # 使用Blues颜色映射（从深蓝到浅蓝）
    cmap_avg = matplotlib.cm.get_cmap('coolwarm')  # '_r' 表示反转
    fig.colorbar(matplotlib.cm.ScalarMappable(norm=matplotlib.colors.Normalize(0.2, 1), cmap=cmap_avg),
                cax=cax_avg, orientation='horizontal').set_ticks([])

    # 下部颜色条：尾延迟（红色系，从浅到深）
    # cax_tail = fig.add_axes([colorbar_left, 0.86, colorbar_length, colorbar_height])
    # 使用Reds颜色映射（从深红到浅红）
    # cmap_tail = matplotlib.cm.get_cmap('Reds')  # '_r' 表示反转
    # fig.colorbar(matplotlib.cm.ScalarMappable(norm=matplotlib.colors.Normalize(0.2, 1), cmap=cmap_tail),
    #             cax=cax_tail, orientation='horizontal').set_ticks([])

    # 添加文字标签
    cax_avg.text(-0.05, 0.5, 'Rd:Wr=0:100', transform=cax_avg.transAxes,
            va='center', ha='right', fontsize=fontSizeMess_colorbar)
    cax_avg.text(1.05, 0.5, 'Rd:Wr=100:0', transform=cax_avg.transAxes,
            va='center', ha='left', fontsize=fontSizeMess_colorbar)
    # 隐藏边框和刻度
    for spine in cax_avg.spines.values():
        spine.set_visible(False)
    cax_avg.tick_params(bottom=False, labelbottom=False)


def final_curves(config, output_dir, dfs_rw, bw_column='bandwidth_smooth', lat_column='latency_smooth', tail_lat_column='p99_latency_mean', lat_unit='cycles', show_metric=False, original_data_points=None):
    """ Plots curves and saves the plot in a file with the provided name

        Parameters:
        config (dictionary) - configuration
        filepath (string) - absolute path to the file where plot is saved
        dfs_rw (dictionary) - maps rd_percentage to corresponding DataFrame
        bw_column (string) - column used for bandwidth in provided dataframe (default: bandwidth_smooth)
        lat_column (string) - column used for latency in provided dataframe (default: latency_smooth)
        tail_lat_column (string) - column used for tail latency in provided dataframe (default: latency_smooth)

        Returns:
        nothing

    """
    print("\n\n***************** in visualization function\n\n")
    # print(dfs_rw)

    plt.rcParams['ytick.direction'] = 'in'  # 将y轴的刻度方向设置向内
    plt.rcParams['xtick.direction'] = 'in'  # 将y轴的刻度方向设置向内

    fig, (ax_left, ax_right) = plt.subplots(1,2, sharex=True, sharey=True)
    

    # Find bandwidth and latency max values to automatically set the limits
    # TODO rn the max latency is set manually because of the image size in inches
    # TODO: change it to get automatically the number of installed DIMMs (might change)
    # 设置横纵坐标
    max_bw_list = []  # 保存每个读写比例下的最大带宽，用于绘制不同读写比例下的带宽跨度 以及x轴坐标范围计算
    max_latency_list = []   # 保存每个读写比例下的最大尾延迟 用于y轴刻度范围计算
    one_way_max_bw = 0    # max(TP0, TP100)

    for rw, df in dfs_rw.items():
        # 计算最大稳定带宽
        y = df[lat_column][::-1]   # 倒序 负载从小到大排列 pause从大到小排列 'avg_latency_mean'
        tail_y = df[tail_lat_column][::-1]  # 'p99_latency_mean'
        x = df[bw_column][::-1]
        max_bw = max(x)     # 当前读写比例的最大带宽

        max_bw_list.append(max_bw)
        max_latency_list.append(max(tail_y))

        # max(TP0, TP100)
        if (rw == 0 or rw == 100) and max_bw > one_way_max_bw:
            one_way_max_bw = max_bw


    max_bw = max(max_bw_list)    # max(TPr)
    max_latency = max(max_latency_list)  # 所有尾延迟最大值
    max_latency_y = max_latency*1.05 if max_latency*1.05<2000 else 2000 # 用于y轴刻度

    plt.tick_params(axis='y',width=3,length=8) # 修改刻度线线粗细width参数，修改刻度字体labelsize参数
    plt.tick_params(axis='x',width=3,length=8) # 修改刻度线线粗细width参数，修改刻度字体labelsize参数
    # 设置默认基础字体大小
    plt.rcParams['font.size'] = fontSizeMess_title
    # 创建图形，不自动调整布局
    fig = plt.figure(figsize=(18, 8))
    fig.subplots_adjust(left=0, right=1, bottom=0, top=1)  # 先清空所有默认边距

    # 手动创建两个紧挨着的子图
    # 左边子图：占据左边50%宽度
    ax_left = fig.add_axes([0.1, 0.15, 0.4, 0.7])  # [left, bottom, width, height]
    # 右边子图：紧挨着左边子图，占据右边50%宽度
    ax_right = fig.add_axes([0.5, 0.15, 0.4, 0.7])  # 注意left=0.5，与左边子图的right=0.5对齐

    # 设置共享坐标轴
    ax_right.sharey(ax_left)
    ax_right.sharex(ax_left)

    # 移除右边子图的Y轴刻度标签（避免重复）
    ax_right.tick_params(labelleft=False)
    set_crossbar(fig)   # 显示颜色条

    # y_ticks = [0,250,500,750,1000,1250,1500]
    y_ticks = [i*250 for i in range(int(max_latency_y/250)+1)]
    # x_ticks = [0,5,10,15,20,25,30]
    if max_bw <= 10:
        step = 2
    elif max_bw <=80:
        step = 5
    else:
        step = int(1.05*max_bw/16)
    x_ticks = [i*step for i in range(math.ceil(1.05*max_bw/step)+1)]
    for ax in [ax_left, ax_right]: 
        # set y
        ax.set_yticks(y_ticks)
        ax.set_yticklabels([str(i) for i in y_ticks], fontsize=fontSizeMess_label)
        ax.set_ylim([0, max_latency_y])
        # set x
        ax.set_xticks(x_ticks)
        if ax==ax_right:
            xtick_labels = [str(i) if idx != 0 else '' for idx, i in enumerate(x_ticks)]
            ax.set_xticklabels(xtick_labels, fontsize=fontSizeMess_label)
        else:
            ax.set_xticklabels([str(i) for i in x_ticks], fontsize=fontSizeMess_label)
        ax.set_xlim([0, 1.05*max_bw])
        
        bwidth = 2.5
        ax.spines['bottom'].set_linewidth(bwidth)
        # ax.spines['left'].set_linewidth(bwidth)
        ax.spines['top'].set_linewidth(bwidth)
        # ax.spines['right'].set_linewidth(bwidth)

    ax_left.spines['left'].set_linewidth(2.5)
    ax_right.spines['right'].set_linewidth(2.5)
    ax.spines['right'].set_linewidth(bwidth)
    # plt.tight_layout()  # 自适应坐标轴长度
    
    # 绘制max_bw
    plot_limit_line(ax_left)
    plot_limit_line(ax_right, 'Reds')
    ax_left.text(max_bw, 150, 
            f'Bandwidth: {max_bw:.1f} GB/s',
            ha='center', va='top',
            fontsize=18,
            bbox=dict(facecolor='none', edgecolor='none', boxstyle='round,pad=0.2',
                linewidth=0.5),
            clip_on=False
            )

    ax_left.set_zorder(3)  # 较高的zorder值在上层 为了让左边超出边框的内容完整显示
    ax_right.set_zorder(2)  # 较低的zorder值在下层
    ax_left.set_ylabel('Mem. Access Lat. (ns) ', fontsize=fontSizeMess_title)
    fig.text(0.5, 0.04, 'Mem. Throughput (GB/s)', ha='center', va='center', 
         fontsize=fontSizeMess_title)

    # 绘图
    metric_data = {}    # 保存指标数据
    for rw, df in dfs_rw.items():
        # 计算最大稳定带宽
        y = df['avg_latency_mean'][::-1]   # 倒序 负载从小到大排列 pause从大到小排列
        tail_y = df['p99_latency_mean'][::-1]
        x = df[bw_column][::-1]
        
        lll, hll, hll_index = get_LLL_and_HLL(x, y)
        llt, hlt, hlt_index = get_LLL_and_HLL(x, tail_y)

        hll_index = len(x)-1-hll_index
        hlt_index = len(x)-1-hlt_index
        # 画图
        ax_left.plot(x, y, color=calculate_color_two_parts(rw), linewidth=1, label=f'rw:{rw}')
        ax_right.plot(x, tail_y, color=calculate_color_two_parts(rw), linewidth=1, label=f'rw:{rw}')

        # 显示4个指标 如果 show_metric==True
        if show_metric:
            # 显示heavy-load latency
            if not np.isnan(hll_index):
                plot = ax_left.plot(x[hll_index], hll, 
                        color='black',          # 黑色实心圆点
                        marker='o',
                        markersize=9,
                        markeredgewidth=0.5,  # 边缘线宽
                        # alpha=0.8,     # 轻微透明
                        clip_on=False,
                        label='heavy-load latency')
            # 显示heavy-load tail latency
            if not np.isnan(hlt_index):
                plot = ax_right.plot(x[hlt_index], hlt, 
                        color='black',          # 黑色实心圆点
                        marker='o',
                        markersize=9,
                        markeredgewidth=0.5,  # 边缘线宽
                        # alpha=0.8,     # 轻微透明
                        clip_on=False,
                        label='heavy-load tail latency')
            # 显示light-load latency 只显示rw=100时的
            # if rw == 100:
            if not np.isnan(lll):
                plot = ax_left.plot(0, lll, 
                        color='black',          # 黑色实心圆点
                        marker='o',
                        markersize=9,
                        markeredgewidth=0.5,  # 边缘线宽
                        # alpha=0.8,     # 轻微透明
                        clip_on=False,
                        label='light-load latency')
            if not np.isnan(llt):
                plot = ax_right.plot(0, llt, 
                        color='black',          # 黑色实心圆点
                        marker='o',
                        markersize=9,
                        markeredgewidth=0.5,  # 边缘线宽
                        # alpha=0.8,     # 轻微透明
                        clip_on=False,
                        label='light-load tail latency')

        # 写到表格
        metric_data[rw] = [lll, hll, llt, hlt]
    
    metric_df = pd.DataFrame.from_dict(
        metric_data, 
        orient='index',  # 以rw比例为行索引
        columns=[
            'light_load_latency(ns)',    # 轻负载平均延迟
            'heavy_load_latency(ns)',   # 重负载平均延迟
            'light_load_tail_latency(ns)',  # 轻负载尾延迟
            'heavy_load_tail_latency(ns)'   # 重负载尾延迟
        ]
    )

    # 重命名行索引列，明确为rw比例
    metric_df.index.name = 'rw_ratio(读占比)'
    metric_df.to_csv(os.path.join(output_dir, 'rw_latency_metrics.csv'))
    # 绘制 Read-Write Mix Gain
    label_y = max_latency_y*0.8
    line_length = 60
    ax_left.vlines(x=one_way_max_bw, ymin=label_y-line_length, ymax=label_y+line_length, 
              colors='red', linewidth=1.5, linestyle='--')
    # print('max_bw', max_bw)
    ax_left.vlines(x=max_bw, ymin=label_y-line_length, ymax=label_y+line_length, 
              colors='red', linewidth=1.5, linestyle='--')
    
    # 2. 添加水平箭头
    arrow = FancyArrowPatch(
        posA=(one_way_max_bw, label_y),  # 箭头左端点
        posB=(max_bw, label_y),  # 箭头右端点
        arrowstyle='<->', mutation_scale=15,
        color='red', linewidth=1.2
    )
    ax_left.add_patch(arrow)
    
    # 3. 添加文本标注
    read_write_mix_gain = (max_bw-one_way_max_bw)/one_way_max_bw * 100
    ax_left.text((max_bw+one_way_max_bw)/2, label_y+100, 
            f'Read-Write Mix Gain: {read_write_mix_gain:.1f} %',
            ha='center', va='top',
            fontsize=15,
            bbox=dict(facecolor='none', edgecolor='none', boxstyle='round,pad=0.2',
                linewidth=0.5),
            clip_on=False
            )
    # avg lat, tail lat的标注
    fig.text(x=0.11, y=0.875, 
            s='Avg Lat',
            ha='left', va='center',
            fontsize=fontSizeMess_title-10,
            )

    fig.text(x=0.82, y=0.875, 
            s='Tail Lat',
            ha='left', va='center',
            fontsize=fontSizeMess_title-10,
            )
    
    fig.savefig(os.path.join(output_dir, 'bandwidth-latency.pdf'), bbox_inches='tight',pad_inches=0.1)

    # fig_plotly = tls.mpl_to_plotly(fig)

    # # 保存为 HTML 文件
    # fig = go.Figure(fig_plotly)
    # fig.write_html('bandwith-latency-asic.html')
    # plt.close()

    # make_custom_legend()


def final_curves_thread_bw(config, filepath, dfs_rw, bw_column='bandwidth_smooth'):
    """ Plots curves and saves the plot in a file with the provided name

        Parameters:
        config (dictionary) - configuration
        filepath (string) - absolute path to the file where plot is saved
        dfs_rw (dictionary) - maps rd_percentage to corresponding DataFrame
        bw_column (string) - column used for bandwidth in provided dataframe (default: bandwidth_smooth)

        Returns:
        nothing

    """
    print("\n\n***************** in visualization function\n\n")
    # print(dfs_rw)

    fig, ax = plt.subplots(1,1, figsize=(13,9))

    # Find bandwidth and latency max values to automatically set the limits
    # TODO rn the max latency is set manually because of the image size in inches
    # TODO: change it to get automatically the number of installed DIMMs (might change)
    max_bw_list = []
    max_thread_list = []
    for rw, df in dfs_rw.items():
        max_bw_list.append(max(df[bw_column]))
        max_thread_list.append(df.shape[0])

    max_y = max(max_bw_list)
    max_x = max(max_thread_list)
    plt.rcParams['ytick.direction'] = 'in'  # 将y轴的刻度方向设置向内
    plt.tick_params(axis='y',width=3,length=8) # 修改刻度线线粗细width参数，修改刻度字体labelsize参数
    plt.gca().set_xlim([0, max_x])
    if max_x <= 9:
        x_ticks = [i+1 for i in range(max_x)]
    else:
        step = math.ceil(max_x / 9)
        x_ticks = [i*step for i in range(math.ceil(max_x/step)+1)]
    plt.gca().set_xticks(x_ticks)
    plt.gca().set_xticklabels([str(i) for i in x_ticks], fontsize=fontSizeMess_label)

    if max_y <= 5:
        y_step = 1
    elif max_y <= 10:
        step = 2
    elif max_y <=50:
        step = 5
    else:
        step = int(max_y/10)
    y_ticks = [i*step for i in range(math.ceil(max_y/step)+1)]
    plt.gca().set_yticks(y_ticks)
    plt.gca().set_yticklabels([str(i) for i in y_ticks], fontsize=fontSizeMess_label)
    plt.gca().set_ylim([0, y_ticks[-1]])
    
    plt.rcParams['font.size'] = fontSizeMess_title

    ax.set_xlabel('Num of threads', fontsize=fontSizeMess_title)
    ax.set_ylabel('Mem. Throughput [GB/s]', fontsize=fontSizeMess_title)
    
    # 设置边框宽度
    bwidth = 2.5
    ax = plt.gca()  # 获取边框
    # ax.spines['top'].set_color('red')  # 设置上‘脊梁’为红色
    # ax.spines['right'].set_color('none')  # 设置上‘脊梁’为无色
    ax.spines['bottom'].set_linewidth(bwidth)
    ax.spines['left'].set_linewidth(bwidth)
    ax.spines['top'].set_linewidth(bwidth)
    ax.spines['right'].set_linewidth(bwidth)

    # make_custom_legend(ax, mem_type, mem_freq, list(dfs_rw.keys()))
    # plot_stream_line(ax, config)

    for rw, df in dfs_rw.items():
        plot = ax.plot(df['thread'], df[bw_column], color=calculate_color_two_parts(rw), linewidth=1)

    # add color bar
    fig.subplots_adjust(top=0.8)   # 主图在竖直方向上的占比
    # 定义颜色条位置和长度参数
    colorbar_length = 0.3  # 颜色条长度（占图形宽度的比例）
    colorbar_left = (1 - colorbar_length) / 2 + 0.02 # 居中计算
    colorbar_height = 0.03
    # 蓝色系，从浅到深
    cax = fig.add_axes([colorbar_left, 0.81, colorbar_length, colorbar_height])
    # 使用Blues颜色映射
    cmap = matplotlib.cm.get_cmap('coolwarm')  # '_r' 表示反转
    fig.colorbar(matplotlib.cm.ScalarMappable(norm=matplotlib.colors.Normalize(0.2, 1), cmap=cmap),
                cax=cax, orientation='horizontal').set_ticks([])
    # 添加文字标签
    cax.text(-0.05, 0.5, 'Rd:Wr=0:100', transform=cax.transAxes,
                va='center', ha='right', fontsize=fontSizeMess_colorbar)
    cax.text(1.05, 0.5, 'Rd:Wr=100:0', transform=cax.transAxes,
                va='center', ha='left', fontsize=fontSizeMess_colorbar)
    # 隐藏边框和刻度
    for spine in cax.spines.values():
        spine.set_visible(False)
    cax.tick_params(bottom=False, labelbottom=False)

    # fig.tight_layout()
    fig.savefig(filepath, bbox_inches='tight',pad_inches=0.1)
    plt.close()


def final_curves_thread_bw_instr(config, filepath, dfs_rw, bw_column='bandwidth_mean'):
    fig, ax = plt.subplots(1,1, figsize=(12,7.2))

    # Find bandwidth and latency max values to automatically set the limits
    # TODO rn the max latency is set manually because of the image size in inches
    # TODO: change it to get automatically the number of installed DIMMs (might change)
    max_bw_list = []
    max_thread_list = []
    for rw, df in dfs_rw.items():
        max_bw_list.append(max(df[bw_column]))
        max_thread_list.append(df.shape[0])

    max_y = max(max_bw_list)
    max_x = max(max_thread_list)
    plt.rcParams['ytick.direction'] = 'in'  # 将y轴的刻度方向设置向内
    plt.tick_params(axis='y',width=3,length=8) # 修改刻度线线粗细width参数，修改刻度字体labelsize参数
    plt.gca().set_xlim([0, max_x])
    if max_x <= 9:
        x_ticks = [i+1 for i in range(max_x)]
    else:
        step = math.ceil(max_x / 9)
        x_ticks = [i*step for i in range(math.ceil(max_x/step)+1)]
    plt.gca().set_xticks(x_ticks)
    plt.gca().set_xticklabels([str(i) for i in x_ticks], fontsize=fontSizeMess_label)

    if max_y <= 5:
        y_step = 1
    elif max_y <= 10:
        y_step = 2
    elif max_y <=50:
        y_step = 5
    else:
        y_step = int(max_y/10)
    y_ticks = [i*y_step for i in range(math.ceil(max_y/y_step)+1)]
    plt.gca().set_yticks(y_ticks)
    plt.gca().set_yticklabels([str(i) for i in y_ticks], fontsize=fontSizeMess_label)
    plt.gca().set_ylim([0, y_ticks[-1]])
    
    plt.rcParams['font.size'] = fontSizeMess_title

    ax.set_xlabel('Num of threads', fontsize=fontSizeMess_title)
    ax.set_ylabel('Mem. Throughput [GB/s]', fontsize=fontSizeMess_title)
    
    # 设置边框宽度
    bwidth = 2.5
    ax = plt.gca()  # 获取边框
    # ax.spines['top'].set_color('red')  # 设置上‘脊梁’为红色
    # ax.spines['right'].set_color('none')  # 设置上‘脊梁’为无色
    ax.spines['bottom'].set_linewidth(bwidth)
    ax.spines['left'].set_linewidth(bwidth)
    ax.spines['top'].set_linewidth(bwidth)
    ax.spines['right'].set_linewidth(bwidth)

    # make_custom_legend(ax, mem_type, mem_freq, list(dfs_rw.keys()))
    # plot_stream_line(ax, config)

    for instruction, df in dfs_rw.items():
        plot = ax.plot(df['thread'], df[bw_column], color=calculate_color_instruction(instruction), linewidth=2, marker='o', label=instruction)


    # set legend and sort legend
    # 1. 获取所有实际绘制的句柄和标签
    handles, labels = ax.get_legend_handles_labels()
    # 2. 定义规则：clwb 必须在 ntstore 之后，其他指令保留原顺序
    sorted_labels = []
    # 第一步：先加所有非 clwb/ntstore 的标签（保留原顺序）
    for label in labels:
        if label not in ['clwb', 'ntstore']:
            sorted_labels.append(label)
    # 第二步：加 ntstore（如果存在）
    if 'ntstore' in labels:
        sorted_labels.append('ntstore')
    # 第三步：加 clwb（如果存在）
    if 'clwb' in labels:
        sorted_labels.append('store+clwb')
    sorted_handles = [handles[labels.index(l.replace('store+clwb','clwb'))] for l in sorted_labels]

    # 设置显示的列数
    num_of_instr = len(dfs_rw)
    if num_of_instr==4:
        bbox_to_anchor=(0.5, 1.05)
        ncol=4
        handlelength=3.8
    else:
        ncol=3
        handlelength=4.0
        if num_of_instr<=3:
            bbox_to_anchor=(0.5, 1.05)
        else:
            bbox_to_anchor=(0.5, 1.06)
    ax.legend(sorted_handles, sorted_labels,
        loc='center', bbox_to_anchor=bbox_to_anchor, borderaxespad=0, ncol=ncol, 
        fontsize=fontSizeMess_colorbar,
        frameon=False,
        handleheight=1.2,          # 句柄高度
        handlelength=handlelength
    )
    
    fig.savefig(filepath, bbox_inches='tight',pad_inches=0.1)
    plt.close()


def plot_cdf_pause(filepath, bw_list, delay_counts, pause_list, labels=None,figsize=(12, 7), dpi=300):
    """
    绘制同一读写比例下，不同pause值时的延迟分布曲线
    
    参数:
    filepath: PDF文件路径，保存图表为PDF
    bw_list: 一维数组；每个带宽值对应一条延迟CDF曲线；用来计算颜色深浅
    pause_list: 带宽值对应的pause值
    delay_counts: 二维数组，每行代表一个数据集的延迟计数
    labels: 列表，每条曲线的标签
    figsize: 图表大小
    dpi: 图像分辨率
    """

    # 确保输入是numpy数组
    delay_counts = np.array(delay_counts)
    
    # 如果是一维数组，转换为二维数组
    if delay_counts.ndim == 1:
        delay_counts = delay_counts.reshape(1, -1)
    
    # 检查数据类型并尝试转换为数值
    if delay_counts.dtype == 'object' or delay_counts.dtype.kind in ('S', 'U'):
        try:
            delay_counts = delay_counts.astype(float)
            print("数据已转换为数值类型")
        except ValueError as e:
            raise ValueError(f"无法将数据转换为数值类型: {e}")
    
    # 生成延迟值数组(下标即为延迟值)
    delays = np.arange(delay_counts.shape[1])
    max_bw = np.max(bw_list)
    
    # 创建图表
    plt.figure(figsize=figsize, dpi=dpi)

    # 绘制每条曲线
    p99_latency_list = []
    for i in range(delay_counts.shape[0]):
        # 获取当前数据集
        current_counts = delay_counts[i]
        
        # 计算总样本数
        total_samples = np.sum(current_counts)
        if total_samples == 0:
            print(f"警告: 数据集 {i+1} 的总样本数为0，跳过此曲线")
            continue
        
        # 计算非零延迟值及其对应计数
        non_zero_indices = np.where(current_counts > 0)[0]
        non_zero_delays = delays[non_zero_indices]
        non_zero_counts = current_counts[non_zero_indices]
        
        # 计算累积计数
        cumulative_counts = np.cumsum(non_zero_counts)
        
        # 计算累积概率(CDF)
        cdf = cumulative_counts / total_samples
        
        # 确定当前曲线的标签、颜色和线型
        curve_label = f"pause {pause_list[i]}"
        if labels is not None and i < len(labels):
            curve_label = labels[i]
        
        # 绘制CDF曲线
        plt.plot(non_zero_delays, cdf, color=calculate_color_bw(bw_list[i], max_bw),
                 linewidth=1, label=f'{curve_label}')

        # p99_latency
        p99_latency = np.searchsorted(cumulative_counts, total_samples*0.99, side='right')
        p99_latency_list.append(p99_latency)
    
    plt.xlabel("Latency(ns)", fontsize=fontSizeMess_title-10)
    plt.ylabel("CDF", fontsize=fontSizeMess_title-10)
    max_x = max(p99_latency_list) if max(p99_latency_list)>2500 else 2500
    plt.gca().set_xlim([0, max_x])
    plt.gca().tick_params(axis='both', labelsize=fontSizeMess_label-10)
    plt.grid(True, alpha=0.3)
    
    # 添加图例(固定放在右侧外部)
    handles, labels = plt.gca().get_legend_handles_labels()
    if handles:  # 确保有图例条目
        plt.legend(
            handles=handles,
            labels=labels,
            loc='center left',  # 图例左侧与图表右侧对齐
            bbox_to_anchor=(1.02, 0.5),  # 固定在右侧中部位置
            fancybox=True,
            shadow=True
        )
        
        # 调整图表布局，为图例腾出空间
        plt.subplots_adjust(right=0.75)  # 右侧留出25%的空间

    # 优化y轴显示为百分比
    plt.gca().yaxis.set_major_formatter(FuncFormatter(lambda y, _: f'{y*100:.1f}%'))
    
    # 调整布局
    plt.tight_layout()
    
    # 保存为PDF(如果指定了路径)
    if filepath:
        plt.savefig(filepath, format='pdf', bbox_inches='tight')


def plot_cdf_rw(filepath, rw_list, delay_counts, labels=None,figsize=(12, 8), dpi=300):
    """
    绘制不同读写比例下的延迟分布曲线
    
    参数:
    filepath: PDF文件路径，保存图表为PDF
    rw_list: 读写比例数组 一个读比例对应一个延迟分布
    delay_counts: 二维数组，每行代表一个数据集的延迟计数
    labels: 列表，每条曲线的标签
    figsize: 图表大小
    dpi: 图像分辨率
    """

    # 确保输入是numpy数组
    delay_counts = np.array(delay_counts)
    
    # 如果是一维数组，转换为二维数组
    if delay_counts.ndim == 1:
        delay_counts = delay_counts.reshape(1, -1)
    
    # 检查数据类型并尝试转换为数值
    if delay_counts.dtype == 'object' or delay_counts.dtype.kind in ('S', 'U'):
        try:
            delay_counts = delay_counts.astype(float)
            print("数据已转换为数值类型")
        except ValueError as e:
            raise ValueError(f"无法将数据转换为数值类型: {e}")
    
    # 生成延迟值数组(下标即为延迟值)
    delays = np.arange(delay_counts.shape[1])
    
    # 创建图表
    fig = plt.figure(figsize=figsize, dpi=dpi)

    p99_latency_list = []
    # 绘制每条曲线
    for i in range(delay_counts.shape[0]):
        # 获取当前数据集
        current_counts = delay_counts[i]
        
        # 计算总样本数
        total_samples = np.sum(current_counts)
        if total_samples == 0:
            print(f"警告: 数据集 {i+1} 的总样本数为0，跳过此曲线")
            continue
        
        # 计算非零延迟值及其对应计数
        non_zero_indices = np.where(current_counts > 0)[0]
        non_zero_delays = delays[non_zero_indices]
        non_zero_counts = current_counts[non_zero_indices]
        
        # 计算累积计数
        cumulative_counts = np.cumsum(non_zero_counts)
        
        # 计算累积概率(CDF)
        cdf = cumulative_counts / total_samples
        
        # 绘制CDF曲线
        plt.plot(non_zero_delays, cdf, color=calculate_color_two_parts(rw_list[i]), linewidth=1)

        # p99_latency
        p99_latency = np.searchsorted(cumulative_counts, total_samples*0.99, side='right')
        p99_latency_list.append(p99_latency)

    plt.xlabel("Latency(ns)", fontsize=fontSizeMess_title-10)
    plt.ylabel("CDF", fontsize=fontSizeMess_title-10)
    max_x = max(p99_latency_list) if max(p99_latency_list)>2500 else 2500
    plt.gca().set_xlim([0, max_x])
    plt.gca().tick_params(axis='both', labelsize=fontSizeMess_label-10)
    plt.grid(True, alpha=0.3)
    # 优化y轴显示为百分比
    plt.gca().yaxis.set_major_formatter(FuncFormatter(lambda y, _: f'{y*100:.1f}%'))

    # add color bar
    fig.subplots_adjust(top=0.8)   # 主图在竖直方向上的占比
    # 定义颜色条位置和长度参数
    colorbar_length = 0.3  # 颜色条长度（占图形宽度的比例）
    colorbar_left = (1 - colorbar_length) / 2 + 0.02 # 居中计算
    colorbar_height = 0.03
    # 蓝色系，从浅到深
    cax = fig.add_axes([colorbar_left, 0.81, colorbar_length, colorbar_height])
    # 使用Blues颜色映射
    cmap = matplotlib.cm.get_cmap('coolwarm')  # '_r' 表示反转
    fig.colorbar(matplotlib.cm.ScalarMappable(norm=matplotlib.colors.Normalize(0.2, 1), cmap=cmap),
                cax=cax, orientation='horizontal').set_ticks([])
    # 添加文字标签
    cax.text(-0.05, 0.5, 'Rd:Wr=0:100', transform=cax.transAxes,
                va='center', ha='right', fontsize=fontSizeMess_colorbar)
    cax.text(1.05, 0.5, 'Rd:Wr=100:0', transform=cax.transAxes,
                va='center', ha='left', fontsize=fontSizeMess_colorbar)
    # 隐藏边框和刻度
    for spine in cax.spines.values():
        spine.set_visible(False)
    cax.tick_params(bottom=False, labelbottom=False)

    
    # 保存为PDF(如果指定了路径)
    if filepath:
        plt.savefig(filepath, format='pdf', bbox_inches='tight')


def final_curves_rd_bw(config, filepath, df_bw, bw_column='bandwidth_mean'):
    fig, ax = plt.subplots(1,1, figsize=(12,7.2))

    # Find bandwidth and latency max values to automatically set the limits
    # TODO rn the max latency is set manually because of the image size in inches
    # TODO: change it to get automatically the number of installed DIMMs (might change)
    
    max_bw = max(df_bw[bw_column])
    min_bw = min(df_bw[bw_column])
    max_rd = max(df_bw['rd_percentage'])

    plt.rcParams['ytick.direction'] = 'in'  # 将y轴的刻度方向设置向内
    plt.tick_params(axis='y',width=3,length=8) # 修改刻度线线粗细width参数，修改刻度字体labelsize参数
    plt.gca().set_xlim([0, max_rd])
    x_ticks = [i for i in df_bw['rd_percentage']]
    plt.gca().set_xticks(x_ticks)
    plt.gca().set_xticklabels([str(i) for i in x_ticks], fontsize=fontSizeMess_label-10)

    y_max = int(max_bw)+1
    y_min = int(min_bw)
    print('############ y_max ############')
    print(y_max)
    print('############ y_min ############')
    print(y_min)
    if y_max-3*y_min >= 0:    # 如果y_min=0底部的留白不超过整幅图的1/3的话，y_min就从0开始
        y_min = 0
    print('############ y_min ############')
    print(y_min)
    y_length = y_max-y_min
    if y_length <= 7:
        y_ticks = [y_min+i for i in range(y_length+1)]
    else:
        step = math.ceil(y_max / 7)
        y_ticks = [y_min+i*step for i in range(math.ceil(y_length/step)+1)]
    print('############ y_ticks ############')
    print(y_ticks)
    plt.gca().set_yticks(y_ticks)
    plt.gca().set_yticklabels([str(i) for i in y_ticks], fontsize=fontSizeMess_label)
    plt.gca().set_ylim([y_min, y_ticks[-1]])
    
    plt.rcParams['font.size'] = fontSizeMess_title

    ax.set_xlabel('Read Percentage', fontsize=fontSizeMess_title)
    ax.set_ylabel('Mem. Throughput [GB/s]', fontsize=fontSizeMess_title-5)
    
    # 设置边框宽度
    bwidth = 2.5
    ax = plt.gca()  # 获取边框
    # ax.spines['top'].set_color('red')  # 设置上‘脊梁’为红色
    # ax.spines['right'].set_color('none')  # 设置上‘脊梁’为无色
    ax.spines['bottom'].set_linewidth(bwidth)
    ax.spines['left'].set_linewidth(bwidth)
    ax.spines['top'].set_linewidth(bwidth)
    ax.spines['right'].set_linewidth(bwidth)

    # make_custom_legend(ax, mem_type, mem_freq, list(dfs_rw.keys()))
    # plot_stream_line(ax, config)

    plot = ax.plot(df_bw['rd_percentage'], df_bw[bw_column], color='blue', linewidth=2, marker='o')

    fig.savefig(filepath, bbox_inches='tight',pad_inches=0.1)
    plt.close()
