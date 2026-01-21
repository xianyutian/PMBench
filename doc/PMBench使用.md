# PMBench使用教程

## 一、前置依赖与快速运行

1、在Intel平台上运行需要下载**Intel-PCM**工具并编译，并修改 submit_main.job文件measure_bandwidth()函数中的运行命令行，把路径改成自己的

```bash
timeout 9s numactl -C 0 /home/lt/pcm-202307/build/bin/pcm-memory 5  >>${BW_TOOL_OUTPUT_FILE} 2>&1
```

2、直接以sudo权限运行文件**runner.sh**即开始运行；一般运行时间较长，所以建议挂在后台运行避免中断

```bash
nohup sudo ./runner.sh > runner20251231.log 2>&1 &
```

3、测量的输出在measuring/bw和measuring/lat目录下，文件以 bw_perf_rdpercent_pause和 lat_perf_rdpercent_pause命名（如bw_perf_100_0.txt）

4、图表输出：运行**generate_curves.sh**文件，即可在measuring/output看到输出的3个文件

- bandwidth-latency.csv: 带宽-延迟和带宽-尾延迟的表格

- bandwidth-latency.pdf: 带宽-延迟和带宽-尾延迟曲线图

- rw_latency_metrics.csv: 每个读比例下计算出来的延迟指标结果，包括light-load latency, heavy-load latency, light-load tail latency, heavy-load tail latency


5、中途停止：如果是用sudo kill pid的形式，没什么问题；如果是直接在命令行运行并且用ctrl+c退出的话，一般需要使用命令来把流量生成器关掉。否则它会一直生成内存访问流量。

```bash
sudo pkill stream_mpi
```

## 二、配置文件和参数说明

配置文件在config/sapphireRapids_CXL.toml，许多参数是遗留问题，不是很重要。主要的参数有：

- **cpu-freq**: CPU频率。用于计算延迟，这个值比较重要，在不同机器上往往有不同值。Intel至强第四代的频率可以查找链接[先前产品为 Sapphire Rapids](https://www.intel.cn/content/www/cn/zh/ark/products/codename/126212/products-formerly-sapphire-rapids.html)，取“处理器基本频率”值。关于这个参数的详细介绍见[cpu-freq介绍](cpu-freq简介.md)。
- task-type: 任务类型。一般就使用"bw-lat"绘制带宽-延迟和带宽-尾延迟曲线。工具扩展了几种可能有用的任务类型，具体见task-type介绍.md。
- **stream-core-list**：指定发出内存访问命令的core。建议18个线程以上，不然观察不到延迟非线性上升。
- **ptrchase-core**：指定运行指针追逐（延迟测量）的core，注意不要和stream-core-list有重叠
- **mem-bind-numa**：指定内存访问的numa节点
- **stream-pauses**：指定负载，表示每6条访存指令之间插入的空指令数量。该参数越大则内存系统负载越轻。
- rwratio-min、rwratio-max、**rwratio-step**：读指令占比的最小值，最大值和读指令变化的step；sequence访存模式下rwratio只能是偶数，奇数会失效
- **stream-write-mode**：用哪种写操作去混合。0表示store，1表示nt-store
- **stream-access-mode**：指定发出的访存模式。有4种，0-3分别表示sequence, pseudo-random, fully-random, stride
- stream-random-range：当访存模式为pseudo-random或fully-random时，该参数指定了每次随机访问的窗口大小(byte)。每次在一个窗口内随机访问很多次后，会往后移动窗口，直到数组结束开启新一轮的循环。默认设置为100个数组元素（一个元素64字节）。
- stream-stride-length：当访存模式为stride时，指定每个访问后的跨步长度(byte)。由于一次内存访问是64btye，因而stride=64时相当于sequence模式。
- bw-meas-reps：每次运行（对应曲线上一个点）测量的带宽次数
- lat-meas-reps：每次运行（对应曲线上一个点）测量的延迟次数；修改了之后就只取1，不然在数据处理部分会有一点问题。
- ptrchase-num-instructions：一次延迟测量中，发出的内存访问指令总数
- ptrchase-interval：每多少个访问指令为一组；由于要统计尾延迟，因而这个值不要太大，否则会被中和；如果太小又不是很稳定，在CPU频率为2GHz下设成8比较合适
- ptrchase-array-size：指针追逐的数组大小；该值必须大于4倍的LLC以避免缓存命中。
- lat-max-bucket: 对于延迟测量，有一个数组record_array来记录延迟分布情况，其中record_array[i]表示延迟值等于i+1的个数，而对于大于len(record_array)的延迟值，都放在了record_array数组的最后一个元素内。lat-max-bucket用于设置record_array的长度，默认为10000，对于一般的内存延迟测量该值已经足够，因为几乎没有能够超过10000的延迟。
- ptrchase-output-cdf：是否在延迟测量文件中输出record_array。延迟测量文件会输出平均延迟、尾延迟(p90, p99, p999, p9999)，对于一般的数据分析够用。task-type为"lat-cdf-xxx"时该值必须为true；其他任务类型可以选择为false。

经常设置的加粗了，其他参数可以不用怎么设置，使用默认值即可。

## 三、工具基本原理

分为3个部分：流量生成器、带宽测量和延迟测量

1、流量生成器

代码在src/stream_mpi/src下，申请2个大的数组用来读写，然后有一个循环不断地发出内存访问指令。sequence访问模式在utils_seq.c，这个模式比较简单，是预先写好了50个函数，用汇编指令来发出不同读指令占比的流量；剩下3个模式在utils_rand.c和utils_stride.c文件，流量生成分成3步：

- 申请一段可执行内存
- 根据参数生成不同的内存访问指令，译为机器码后写入可执行内存；代码已经考虑了跳转和约束（避免数组越界）
- 跳转到可执行内存开始生成流量

2、带宽测量

基于PMU（性能监控单元）。Intel上直接使用官方工具Intel-PCM中的pcm-memory即可监控带宽。

3、延迟测量

基于指针追逐。首先生成一个从1开始按顺序排列的数组，然后进行打乱，打乱后生成一个首尾相连的链表，每个节点保存下一个访问节点的地址。然后程序沿链表发出读请求，由于后一个请求地址依赖于前一个请求的读取结果，因而内存访问是序列化的。为了精确测量访存延迟，程序使用汇编语言执行如下操作：

- 使用rdtsc指令记录请求开始前的时间戳
- 执行ptrchase-interval条内存访问指令，并通过mfence等待请求全部完成
- 使用rdtsc指令记录结束的时间戳

将两次时间戳的差值除以ptrchase-interval，把该值作为单次访问请求的延迟。通过重复足够多的次数并进行数据统计，即可得到可靠的平均延迟和尾延迟。