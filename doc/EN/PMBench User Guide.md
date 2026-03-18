# PMBench User Guide

## I. Pre-requisites and Quick Execution

### 1、To run on Intel platforms:

Download and compile the **Intel-PCM** tool first. Then modify the runtime command lines in the `measure_bandwidth()` function within the `runner.sh` and `submit_main.job` files, updating the paths to match your local environment.

```
timeout 9s numactl -C 0 /home/lt/pcm-202307/build/bin/pcm-memory 5  >>${BW_TOOL_OUTPUT_FILE} 2>&1
```

### 2、Execution:

Run the `runner.sh` file directly with **sudo privileges** to start the test. Note that the test typically takes a long time to complete; it is recommended to run it in the background to avoid interruptions.

```
nohup sudo ./runner.sh > runner20251231.log 2>&1 &
```

### 3、Measurement Outputs:

Measurement results are saved in the `measuring/bw` and `measuring/lat` directories. Files are named in the format `bw_perf_rdpercent_pause` and `lat_perf_rdpercent_pause` (e.g., `bw_perf_100_0.txt`).

### 4、Graph Generation:

Execute the `generate_curves.sh` file, and three output files will be generated in the `measuring/output` directory:

- `bandwidth-latency.csv`: A table containing bandwidth-latency and bandwidth-tail latency data.
- `bandwidth-latency.pdf`: A plot depicting bandwidth-latency and bandwidth-tail latency relationships.
- `rw_latency_metrics.csv`: Latency metrics calculated for each read ratio, including light-load latency, heavy-load latency, light-load tail latency, and heavy-load tail latency.

### 5、Stopping the Test Midway:

- No issues will occur if stopping the test via `sudo kill <PID>`.
- If running the test directly in the command line and exiting with `Ctrl+C`, you must manually terminate the traffic generator using dedicated commands. Otherwise, it will continue generating memory access traffic indefinitely.

```
sudo pkill stream_mpi
```

## II. Configuration File and Parameter Description

The configuration file is located at `config/sapphireRapids_CXL.toml`. Many parameters are legacy and not critical. The key parameters are listed below:

- **cpu-freq**: CPU frequency. This parameter is critical for latency calculation and typically varies across different machines. For 4th Gen Intel Xeon processors (codenamed Sapphire Rapids), refer to the link [Products Formerly Sapphire Rapids](https://www.intel.cn/content/www/cn/zh/ark/products/codename/126212/products-formerly-sapphire-rapids.html) to retrieve the "Processor Base Frequency" value. For detailed information about this parameter, see [CPU-Freq Introduction](Cpu-Freq Introduction.md).
- task-type: Task type. The "bw-lat" type is commonly used to generate bandwidth-latency and bandwidth-tail latency curves. The tool extends several additional task types that may be useful; details are available in [Typical Usage Scenarios and Examples of PMBench](Typical Usage Scenarios and Examples of PMBench.md).
- **stream-core-list**: Specifies the CPU cores that issue memory access commands. It is recommended to assign <u>18 or more</u> threads; otherwise, the non-linear rise in latency cannot be observed.
- **ptrchase-core**: Specifies the CPU core running the pointer chase (latency measurement). Ensure there is no overlap with `stream-core-list`.
- **mem-bind-numa**: Specifies the NUMA node for memory access.
- **stream-pauses**: Specifies the workload, representing the number of NOP (no-operation) instructions inserted between every 6 memory access instructions. A larger value indicates a lighter memory system load.
- **rwratio-min, rwratio-max,** **rwratio-step**: Minimum value, maximum value, and increment step of the read instruction ratio. For the `sequence` access mode, `rwratio` must be an even number (odd values will be invalid).
- **stream-write-mode**: Specifies the type of write operation to mix with load operations. `0` indicates `store`, and `1` indicates `nt-store`.
- **stream-access-mode**: Specifies the memory access pattern. There are 4 modes (0-3), corresponding to `sequence`, `pseudo-random`, `fully-random`, and `stride` respectively.
- stream-random-range: For `pseudo-random` or `fully-random` access modes, this parameter specifies the window size (in bytes) for each random access. After multiple random accesses within a window, the window shifts forward until the end of the array, then restarts a new cycle. The default setting is 100 array elements (64 bytes per element).
- stream-stride-length: For the `stride` access mode, specifies the stride length (in bytes) after each access. Since a single memory access is 64 bytes, setting `stride=64` is equivalent to the `sequence` mode.
- bw-meas-reps: Number of bandwidth measurements per run (corresponding to one data point on the curve).
- lat-meas-reps: Number of latency measurements per run (corresponding to one data point on the curve). 
- ptrchase-num-instructions: Total number of memory access instructions issued in a single latency measurement.
- ptrchase-interval: Number of access instructions per group. To accurately count tail latency, this value should not be too large (otherwise, tail latency values will be averaged out); conversely, an overly small value leads to instability. A value of `8` is recommended for CPUs running at 2 GHz.
- ptrchase-array-size: Size of the pointer chase array. This value must be more than 4 times the size of the LLC (Last Level Cache) to avoid cache hits.
- lat-max-bucket: For latency measurement, an array `record_array` is used to store latency distribution: `record_array[i]` represents the count of latencies equal to `i+1`. Latency values exceeding the length of `record_array` are aggregated into the last element of the array. `lat-max-bucket` sets the length of `record_array` (default: 10000), which is sufficient for most memory latency measurements as nearly no latency values exceed 10000.
- ptrchase-output-cdf: Whether to output `record_array` in the latency measurement file. Latency measurement files already include average latency and tail latency (p90, p99, p999, p9999), which are sufficient for general data analysis. This parameter **must be set to `true`** when `task-type` is "lat-cdf-xxx"; it can be set to `false` for other task types.

Frequently modified parameters are **bolded** above. Other parameters can retain their default values without modification.

## III. Basic Principles of the Tool

The tool consists of three core components: Traffic Generator, Bandwidth Profiler, and Latency Profiler.

### 1、Traffic Generator

The source code is located in `src/stream_mpi/src`. It allocates two large arrays for read/write operations and runs an infinite loop to continuously issue memory access instructions:

- The `sequence` access mode is implemented in `utils_seq.c`. This mode is relatively simple: 50 pre-defined functions use assembly instructions to generate traffic with different read instruction ratios.

- The remaining three modes (pseudo-random, fully-random, stride) are implemented in `utils_rand.c` and `utils_stride.c`. Traffic generation for these modes follows three steps:

  - Allocate a block of executable memory;

  - Generate memory access instructions based on input parameters, translate them into machine code, and write the code to the executable memory block (the code accounts for jumps and constraints to avoid array out-of-bounds errors);

  - Jump to the executable memory block to start generating memory traffic.

### 2、Bandwidth Profiler

Bandwidth measurement is based on the **PMU (Performance Monitoring Unit)**. On Intel platforms, the `pcm-memory` tool from Intel’s official **Intel-PCM** suite is used directly to monitor memory bandwidth.

### 3、Latency Profiler

Latency measurement is implemented via the **pointer chase** technique, following these steps:

- Generate an array with sequentially ordered elements starting from 1;
- Shuffle the array and construct a circular linked list where each node stores the address of the next node to be accessed;
- The program issues read requests along the linked list. Since the address of each subsequent request depends on the result of the previous read operation, memory accesses are fully serialized.

To measure memory access latency with high precision, the program executes the following operations in assembly language:

Use the `rdtsc` instruction to record a timestamp before the start of the memory request;

Execute *ptrchase-interval* number of memory access instructions, and wait for all requests to complete using the `mfence` instruction;

Use the `rdtsc` instruction to record a timestamp at the end of the operation.

The latency of a single access request is calculated by dividing the difference between the two timestamps by *ptrchase-interval*. By repeating this process a sufficient number of times and performing statistical analysis on the results, reliable average latency and tail latency values can be obtained.