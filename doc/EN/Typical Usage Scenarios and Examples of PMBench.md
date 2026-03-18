# Typical Usage Scenarios and Examples of PMBench

## I. Notes

There are 4 NUMA nodes on the author's server; among them, Node 0 and Node 1 correspond to Socket 0 and Socket 1 respectively. An xFusion CXL-ASIC device is connected to Socket 1 and recognized as Node 2 and Node 3. The CPU model is Intel(R) Xeon(R) Platinum 8468V CPU. The output of the command `numactl -H` is as follows:

![output of numactl](../fig/numactl.png)

According to the Intel official website, the base frequency of this server is 2.4 GHz. Therefore, in the experiments described below, the `scpu-freq` parameter in `config/sapphireRapids_CXL.toml` is uniformly set to 2.4 GHz, and this setting will not be mentioned again in the subsequent content, as shown below:

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>   
    <tr>     
    	<td>cpu-freq</td>     
        <td>2.4</td>  
    </tr> 
</table>

## II. Generating Bandwidth-Latency and Bandwidth-Tail Latency Curves

This is the most common use case of PMBench. You need to set the `task-type` to **"bw-lat"**, which will not be repeatedly mentioned in the subsequent content of this section.

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>   
    <tr>     
    	<td>task-type</td>     
        <td>bw-lat</td>  
    </tr> 
</table>

This **task-type** is designed to generate dozens of bandwidth-average latency curves and bandwidth-tail latency curves, so as to depict the performance profile of the memory system. The figure below illustrates the curve generation method.

![Diagram of bandwidth-latency curves](../fig/metric.jpg)

The left graph uses a blue color scheme to display the relationship between system throughput and average latency under different read instruction ratios (the proportion of read instructions to the total number of memory access instructions, denoted as $r$), with the shade of color indicating the magnitude of the read ratio — the darker the color, the higher the read ratio. To ensure the clarity of the diagram, only the curves corresponding to several key values of $r$ are presented, and each curve consists of dozens of measurement points. The right graph uses a red color scheme to show the corresponding relationship between throughput and tail latency. Each data point$(x_{r,i}, a_{r,i})$ and $(x_{r,i}, t_{r,i})$ represents the throughput-average latency and throughput-tail latency of a single test respectively, and they are arranged in the order of increasing memory load intensity to form a complete performance curve. The memory load adopted in the test can be composed of different memory access patterns, including sequential, pseudo-random, fully random and strided access, thus generating curves under different access patterns.

There are 3 output files under this task type (stored in `./measuring/output`):

- `bandwidth-latency.csv`: A table containing bandwidth-latency and bandwidth-tail latency data.
- `bandwidth-latency.pdf`: A graph depicting the bandwidth-latency and bandwidth-tail latency relationships.
- `rw_latency_metrics.csv`: Latency metrics calculated for each read ratio, including light-load latency, heavy-load latency, light-load tail latency and heavy-load tail latency.

### 1、Curves of local-ddr

The key parameters are set as follows:

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>    
    <tr>     
    	<td>mem-type</td>     
        <td>"DDR"</td>  
    </tr>
    <tr>     
    	<td>stream-core-list</td>     
        <td>"49 50 51 52 53 54 55 56 57 58 59 60 61 62 63 64 65 66 67 68 69 70 71 72 73 74 75 76 77 78 79 80 81 82 83 84 85 86 87 88 89 90 91 92 93 94 95"</td> 
    </tr>
    <tr>     
    	<td>ptrchase-core</td>     
    	<td>48</td> 
	</tr>
    <tr>     
    	<td>mem-bind-numa</td>     
    	<td>1</td> 
	</tr>
    <tr>     
    	<td>rwratio-min</td>     
    	<td>0</td> 
	</tr>
    <tr>     
    	<td>rwratio-max</td>     
    	<td>100</td> 
	</tr>
    <tr>     
    	<td>rwratio-step</td>     
    	<td>4</td> 
	</tr>
    <tr>
    	<td>stream-pauses</td>     
        <td>[0, 500, 1200,  2000, 2400, 2500, 3000, 4000, 5000, 20000, 50000, 100000, 500000, 1000000]</td> 
    </tr>
    <tr>     
    	<td>stream-write-mode</td>     
        <td>1</td> 
    </tr>
    <tr>     
    	<td>stream-access-mode</td>     
        <td>0</td> 
    </tr>
</table>

Where:

- The NUMA node where the cores specified in `stream-core-list` and `ptrchase-core` reside is the same as the node specified in `mem-bind-numa`. This configuration indicates that the measured bandwidth and latency correspond to **local DDR access**. It is not mandatory to assign a large number of cores to `stream-core-list`; if the bandwidth of the local memory is relatively limited, the number of cores can be appropriately reduced to avoid excessive system load.

- `rwratio-min`, `rwratio-max`, and `rwratio-step` denote the minimum value, maximum value, and increment step of the read instruction ratio respectively. The `step` value **must be set to an even number**. If fine-grained granularity is not required and faster test execution is desired, a larger step value can be configured. Each read-write ratio corresponds to a distinct curve in the final bandwidth-latency plot.

- `stream-write-mode` specifies the type of write instruction used to interleave with load operations. Select `store (value: 0)` or `nt-store (value: 1)` according to specific requirements. `stream-access-mode` indicates the memory access pattern; for detailed explanations, refer to [PMBench User Guide](./PMBench User Guide.md).

The resulting output plot is shown below:

![Bandwidth-latency curves of local-ddr](../fig/local-ddr-seq.jpg)

This graph was measured with two DDR channels, hence the bandwidth values differ from those in the subsequent sections. The figures below all present results for channel=1.

### 2、Curves of remote-ddr

Compared to local-ddr, only the mem-bind-numa parameter needs to be modified:

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>   
    <tr>     
    	<td>mem-bind-numa</td>     
        <td>0</td>  
    </tr> 
</table>

### 3、Curves of local-cxl

Compared to local-ddr, the mem-type and mem-bind-numa parameters need to be modified:

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>   
    <tr>     
    	<td>mem-type</td>     
        <td>"CXL"</td>  
    </tr> 
    <tr>     
    	<td>mem-bind-numa</td>     
        <td>2</td>  
    </tr> 
</table>

CXL devices typically have relatively low bandwidth and do not require numerous threads to generate memory access traffic; consequently, the number of cores in the stream-core-list may be appropriately reduced:

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>   
    <tr>     
    	<td>stream-core-list</td>     
        <td>"49 50 51 52 53 54 55 56 57 58 59 60 61 62 63 64 65 66 67 68 69 70 71 72 73 74 75 76 77 78 79 80 81 82 83"</td>  
    </tr> 
</table>

### 4、Curves of remote-cxl

Compared to local-ddr, the following parameters require modification: mem-type, stream-core-list, ptrchase-core, and mem-bind-numa.

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>   
    <tr>     
    	<td>mem-type</td>     
        <td>"CXL"</td>  
    </tr> 
    <tr>     
    	<td>stream-core-list</td>     
        <td>"1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32 33 34 35"</td>  
    </tr> 
    <tr>     
    	<td>ptrchase-core</td>     
        <td>0</td>  
    </tr> 
    <tr>     
    	<td>mem-bind-numa</td>     
        <td>2</td>  
    </tr> 
</table>

## III. Generating Thread-Bandwidth Curves

### 1、Thread-Bandwidth curve of local-ddr

The task-type must be specified as 'thread-bw'.

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>   
    <tr>     
    	<td>task-type</td>     
        <td>"thread-bw"</td>  
    </tr> 
</table>

This task primarily measures how memory bandwidth changes with increasing threads (e.g., the number of threads required to reach saturation). Similar to the bandwidth-latency curve, each read ratio corresponds to a separate curve. This task generates two output files:

- `thread-bandwidth.pdf`: Trend graph showing bandwidth variation with threads

- `thread-bandwidth.csv`: The corresponding tabular file

Other configuration parameters are as follows:

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>    
    <tr>     
    	<td>mem-type</td>     
        <td>"DDR"</td>  
    </tr>
    <tr>     
    	<td>stream-core-list</td>     
        <td>"49 50 51 52 53 54 55 56 57 58 59 60 61 62 63 64 65 66 67 68 69 70 71 72"</td> 
    </tr>
    <tr>     
    	<td>mem-bind-numa</td>     
    	<td>1</td> 
	</tr>
    <tr>     
    	<td>rwratio-min</td>     
    	<td>0</td> 
	</tr>
    <tr>     
    	<td>rwratio-max</td>     
    	<td>100</td> 
	</tr>
    <tr>     
    	<td>rwratio-step</td>     
    	<td>10</td> 
	</tr>
    <tr>     
    	<td>stream-write-mode</td>     
        <td>1</td> 
    </tr>
    <tr>     
    	<td>stream-access-mode</td>     
        <td>0</td> 
    </tr>
</table>

Similarly, `stream-write-mode` and `stream-access-mode` can be configured according to your requirements. The number of stream-core instances should be set based on your specific circumstances, provided that bandwidth saturation can be observed. The output is as follows:

![local-ddr thread-bw curve](../fig/thread-bandwidth.png)

### 2、Thread-Bandwidth curve for three types of instructions on local-ddr

This approach is arguably more practical than the previous one. Rather than determining the number of threads at which bandwidth saturates under varying read-write ratios, one typically focuses on the specific number of threads at which bandwidth saturates for the three distinct memory instructions: **load, store, and non-temporal store**. This mode requires setting the `task-type` to '**thread-bw-lsn**'. Only the `stream-core-list`, `mem-type`, and `mem-bind-numa` parameters need to be configured, matching the previous example (other parameters are irrelevant for this task type and may be set to arbitrary values). Sample output is as follows:

![local-ddr three types of instructions](../fig/thread-bandwidth-instruction.png)

It should be noted that in this mode, only the **write bandwidth** is counted for accesses using `store` and `nt-store`.

### 3、Thread-Bandwidth curves for remote-ddr and cxl

Refer to the configuration method for local DDR: simply modify the parameters `mem-type`, `stream-core-list`, and `mem-bind-numa` according to the instructions in `Section II`. No further elaboration will be provided here. **All subsequent examples will be based on local DDR**, and other memory tiers will not be repeated.

## IV. Generating Latency Cumulative Distribution Function (CDF) Plots

For cumulative distribution analysis of latency, there are two task types available: **`lat-cdf-rw-vary`** and **`lat-cdf-bw-vary`**. It is required to set the parameter `ptrchase-output-cdf` to `true`.

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>   
    <tr>     
    	<td>ptrchase-output-cdf</td>     
        <td>"true"</td>  
    </tr> 
</table>

### 1、Same workload with different read-write ratios

This task type compares the latency distribution of memory requests with different read-write ratios under the conditions of **identical threads** and a **fixed pause value** (setting this value to 0 is practically meaningful). It is required to set the `task-type` to **"lat-cdf-rw-vary"**, and only a single value can be specified for the `pause` parameter. An example configuration is shown below:

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>    
    <tr>     
    	<td>mem-type</td>     
        <td>"DDR"</td>  
    </tr>
    <tr>     
    	<td>task-type</td>     
        <td>"lat-cdf-rw-vary"</td>  
    </tr>
    <tr>     
    	<td>stream-core-list</td>     
        <td>"49 50 51 52 53 54 55 56 57 58 59 60 61 62 63 64"</td> 
    </tr>
    <tr>     
    	<td>mem-bind-numa</td>     
    	<td>1</td> 
	</tr>
    <tr>     
    	<td>rwratio-min</td>     
    	<td>0</td> 
	</tr>
    <tr>     
    	<td>rwratio-max</td>     
    	<td>100</td> 
	</tr>
    <tr>     
    	<td>rwratio-step</td>     
    	<td>10</td> 
	</tr>
    <tr>     
    	<td>stream-write-mode</td>     
        <td>1</td> 
    </tr>
    <tr>     
    	<td>stream-access-mode</td>     
        <td>0</td> 
    </tr>
    <tr>     
    	<td>pauses</td>     
    	<td>[0]</td> 
	</tr>
    <tr>     
    	<td>ptrchase-core</td>     
    	<td>48</td> 
	</tr>
</table>

For the sake of obtaining results quickly, the number of `stream-core` has been reduced here. In practical applications, the number can be set to **24 or more**. The generated outputs are as follows:

![local-ddr latency CDF curve](../fig/lat-cdf-bw.png)

### 2、Same Read-Write Ratio with Varying Workloads

This task type compares the latency distribution of memory requests under different workloads (i.e., different bandwidths) while keeping the number of threads and the read-write ratio consistent. You need to specify the `task-type` as **"lat-cdf-bw-vary"**, and the `rwratio` parameter must be set to a single fixed value (i.e., `rwratio-min = rwratio-max`). A sample configuration is as follows:

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>     
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>    
    <tr>     
    	<td>mem-type</td>     
        <td>"DDR"</td>  
    </tr>
    <tr>     
    	<td>task-type</td>     
        <td>"lat-cdf-bw-vary"</td>  
    </tr>
    <tr>     
    	<td>stream-core-list</td>     
        <td>"49 50 51 52 53 54 55 56 57 58 59 60 61 62 63 64"</td> 
    </tr>
    <tr>     
    	<td>mem-bind-numa</td>     
    	<td>1</td> 
	</tr>
    <tr>     
    	<td>rwratio-min</td>     
    	<td>100</td> 
	</tr>
    <tr>     
    	<td>rwratio-max</td>     
    	<td>100</td> 
	</tr>
    <tr>     
    	<td>stream-write-mode</td>     
        <td>1</td> 
    </tr>
    <tr>     
    	<td>stream-access-mode</td>     
        <td>0</td> 
    </tr>
    <tr>     
    	<td>pauses</td>     
    	<td>[0, 100, 200, 500, 2000, 5000, 10000, 100000]</td> 
	</tr>
    <tr>     
    	<td>ptrchase-core</td>     
    	<td>48</td> 
	</tr>
</table>

The generated output is shown below:

![local-ddr latency CDF curve](../fig/lat-cdf-pause.png)

## V. Generating Read-Write Ratio vs. Bandwidth Curves

This task type is used to observe the variation of bandwidth with read-write ratios in a more intuitive manner. For this task mode, it is recommended to set `pauses` to **0** and allocate a sufficient number of threads (i.e., configure **an adequate number of cores** in `stream-core-list`) to obtain the **saturated bandwidth**. A sample configuration is shown below:

<table style="width: 100%;"> 
    <col style="width: 30%;"> 
    <col style="width: 70%;"> 
    <tr>
        <th>Parameter name</th>
        <th>Set value</th>  
    </tr>
    <tr>
    	<td>mem-type</td>     
        <td>"DDR"</td>  
    </tr>
    <tr>
    	<td>task-type</td>     
        <td>"rd-percentage-bw"</td>  
    </tr>
    <tr> 
    	<td>stream-core-list</td>     
        <td>"49 50 51 52 53 54 55 56 57 58 59 60 61 62 63 64 65 66 67 68 69 70 71 72 73 74 75 76 77 78 79 80 81 82 83 84 85 86 87 88 89 90 91 92 93 94 95"</td> 
    </tr>
    <tr>
    	<td>mem-bind-numa</td>     
    	<td>1</td> 
	</tr>
    <tr>
    	<td>rwratio-min</td>     
    	<td>0</td> 
	</tr>
    <tr>
    	<td>rwratio-max</td>     
    	<td>100</td> 
	</tr>
    <tr>
    	<td>rwratio-step</td>     
    	<td>4</td> 
	</tr>
    <tr> 
    	<td>stream-write-mode</td>     
        <td>1</td> 
    </tr>
    <tr>
    	<td>stream-access-mode</td>     
        <td>0</td> 
    </tr>
    <tr>
    	<td>pauses</td>     
    	<td>[0]</td> 
	</tr>
</table>

The generated output is shown below:

![rd-percentage-bw curve of local-ddr](../fig/rd-percentage-bw.png)

All subsequent task types are derived from the first one. The bandwidth-latency curves provide a **comprehensive characterization of the system performance**, while the other curves only offer observations from specific perspectives. You can customize your own running scripts in `runner.sh` and add custom data processing logic in the `processing` directory to extend test cases according to your requirements.

In the `config` directory, there is an exemplary configuration file for each task type. When using them, you can replace the content of the `sapphireRapids_CXL.toml` file with the content from the corresponding exemplary file.