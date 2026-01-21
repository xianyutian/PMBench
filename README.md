# PMBench: A Holistic Benchmark for Pooled Memory Systems

This repository is tuned and modified to generate bandwidth--latency curves on a dual-socket intel server. 
This project is a derivative of the https://github.com/bsc-mem/Mess-benchmark repository.


## System configuration and Prerequisites

- Linux (tested version 5.14.0).
- Intel PCM (tested with 202307 Release; https://github.com/intel/pcm/releases/tag/202307).
- Intel compiler (tested with gcc 11.4.1).
- numactl
- Python 3 with following packages: matplotlib, toml, Pyarrow, and seaborn. 
 


## How to run the PMBench benchmark 
Fisrt, we modifeid the `config/sapphireRapids_CXL.toml` file to represent your system. Then: 

```
sudo ./runner.sh 
```


## To generate bandwidth--latency curves
After the `runner.sh` script is finished, execute the script below:

``` 
./generateCurves.sh 
```


## Notes

- Ensure that you have access to uncore counters. Ensure that the system is configured such that perf_event_paranoid is -1. We can check the status of perf_event_paranoid at /proc/sys/kernel/perf_event_paranoid. We can also configure it with the command below: 

```
echo -1 > /proc/sys/kernel/perf_event_paranoid

```

- In this experiment, to read hardware counters related to CXL, we use Intel PCM. To work properly we needed to run the workflow (runner.sh) as sudo  
```
sudo ./runner.sh 
```

For more tutorials and user cases, please refer to the ./doc directory.