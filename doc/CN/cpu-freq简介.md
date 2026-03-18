一、TSC简介

即TIME-STAMP COUNTER，时间戳计数器。从 [ Pentium](https://www.ichenfu.com/2024/11/11/facts-about-x86-tsc/#) [ 处理器](https://www.ichenfu.com/2024/11/11/facts-about-x86-tsc/#)开始，Intel 64 和 IA-32 架构定义了一种时间戳计数器机制（TSC），可以用于监控和识别处理器事件的相对时间。早期CPU上TSC作为时钟源存在很多问题：

- TSC跟着CPU运行频率变化而变化（例如Intel的SpeedStep技术会动态调整CPU频率以节省能耗），导致基于TSC的时间测量出现偏差
- SMP架构下core间不同步，意味着一个core上的tsc与其它core上不一样，并且跳变的频率也不同。

后续Intel推出的新CPU做了2个增强：

- constant_tsc：含义是以固定的频率跳动，与CPU当前的频率无关。
- nonstop_tsc：进入C-State也不会停止跳动。

基于这2个特性组合，称为 **[invariant tsc](https://zhida.zhihu.com/search?content_id=185280361&content_type=Article&match_order=1&q=invariant+tsc&zhida_source=entity)**，即tsc是以理想中的恒定频率跳动，但具体以哪种频率跳动，不同的机器上该频率值往往不同。至于SMP架构下同步问题，由内核来探测判定。

二、TSC频率获取

1、查询Intel官网（推荐）

在官网[英特尔® 至强® 处理器 - 服务器、数据中心和人工智能处理器](https://www.intel.cn/content/www/cn/zh/products/details/processors/xeon.html)或[Intel® Processors – Intel](https://www.intel.com/content/www/us/en/products/details/processors.html)，选择自己服务器的CPU型号，查询CPU的详细信息。取"处理器基本频率"或者"Processor Base Frequency"项。

2、终端获取（不一定都能获取）

```
sudo bpftrace -e 'BEGIN { printf("%u\n", *kaddr("tsc_khz")); exit(); }' 2>/dev/null | grep '^[1-9]'
```

3、编译运行项目路径下的tsc_freq.c文件，可大致计算出该频率。

三、TSC应用

获得当前机器的TSC频率之后，**把配置文件中cpu-freq一项修改为相应的频率值**。这一步很重要，否则测量得到的延迟会有偏差。

