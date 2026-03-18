# CPU-FREQ Introduction

## I. Overview of TSC

TSC (Time-Stamp Counter) is a timestamp counter mechanism. Introduced with Intel Pentium processors, the Intel 64 and IA-32 architectures define the TSC mechanism, which is used to monitor and identify the relative timing of processor events. Early CPUs had significant issues with using TSC as a clock source:

- The TSC value fluctuates with the CPU’s operating frequency (e.g., Intel SpeedStep technology dynamically adjusts CPU frequency to save power), leading to inaccuracies in time measurements based on TSC.

- TSC values are not synchronized across cores in SMP (Symmetric Multi-Processing) architectures — meaning the TSC value on one core differs from that on other cores, and the frequency of TSC increments also varies between cores.

Subsequent Intel CPUs introduced two key enhancements to address these issues:

- `constant_tsc`: The TSC increments at a fixed frequency, independent of the CPU’s current operating frequency.
- `nonstop_tsc`: The TSC continues incrementing even when the CPU enters C-States (low-power idle states).

The combination of these two features is known as **invariant TSC**, where the TSC increments at an ideally constant frequency. However, the specific frequency at which the TSC increments tends to vary across different machines. For the synchronization issue in SMP architectures, the kernel detects and validates TSC consistency across cores.

## II. Obtaining the TSC Frequency

### 1、Query the Intel Official Website (Recommended)

Visit the Intel official websites:

[Intel® Xeon® Processors – Servers, Data Centers, and AI Processors (Chinese)](https://www.intel.cn/content/www/cn/zh/products/details/processors/xeon.html)

or

[Intel® Processors – Intel (English)](https://www.intel.com/content/www/us/en/products/details/processors.html)

Select your server’s CPU model and check its detailed specifications. Retrieve the value of **"Processor Base Frequency"** (or its Chinese equivalent "处理器基本频率").

### 2、Obtain via Terminal (Not Universally Applicable)

```
sudo bpftrace -e 'BEGIN { printf("%u\n", *kaddr("tsc_khz")); exit(); }' 2>/dev/null | grep '^[1-9]'
```

### 3、Compile and Run the `tsc_freq.c` File (Approximate Calculation)

Compile and execute the `tsc_freq.c` file in the project directory; this will yield an approximate value of the TSC frequency.

## III. TSC Application

After obtaining the TSC frequency of the target machine, **update the `cpu-freq` parameter in the configuration file to this frequency value**. This step is critical — failure to do so will result in inaccurate latency measurements.