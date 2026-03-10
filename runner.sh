#!/bin/bash

./create_runner_config.sh config/sapphireRapids_CXL.toml 
# Load the variables defined in the config.sh into the current environment
. ./config.sh
# export the variables defined in the config.sh
VAR_NAMES=$(grep -E '^[A-Za-z0-9_]+=' config.sh | awk -F'=' '{print $1}')
export $VAR_NAMES


###########################
# Setting the working dir #
###########################

# Setting working dir, output dir, and compiling the benchmarks according to the
# configuration file
export ROOT_DIR="$(pwd)"
export ATE="$(date +"%d-%m-%Y-%H_%M_%S")"
# OUTPUT="${NAME}_${MEM_TYPE}_${MEM_FREQ}_${DATE}/"
export OUTPUT_DIR="${ROOT_DIR}/measuring/${OUTPUT}"

export OUTPUT_DIR_BW="${OUTPUT_DIR}/bw"
export OUTPUT_DIR_LAT="${OUTPUT_DIR}/lat"
export OUTPUT_DIR_LOG="${OUTPUT_DIR}/log"

mkdir -p ${OUTPUT_DIR_BW}       # home/lt/mess-dram/measuring/bw
mkdir -p ${OUTPUT_DIR_LAT}
mkdir -p ${OUTPUT_DIR_LOG}

export STREAM_DIR="${ROOT_DIR}/src/stream_mpi/"
export PTRCHASE_DIR="${ROOT_DIR}/src/ptr_chase/"   # 指针追逐的程序

echo "*********** Working dir set. Compiling Stream..."
cd ${STREAM_DIR}

make clean && make
echo "*********** Stream compiled successfully. Compiling Ptr_chase..."


# ptrchase的一些参数配置，指令个数，迭代次数，数组大小
cd ${PTRCHASE_DIR}
# TODO check about the mpicc module or at least add it to the documentation as a required package
make clean && make
echo "*********** Ptr_chase compiled successfully."
echo "*********** Starting StressMe..."


# clear output directories
# 先清空output目录下的所有东西 。？结合前面的把output根据日期分类的删除了 可能是因为输出数据占的内存太大了
cd ${OUTPUT_DIR_LOG}
rm *
rm .*
cd ${OUTPUT_DIR_BW}
rm *
rm .*
cd ${OUTPUT_DIR_LAT}
rm *
rm .*
rm ../output/*


cd ${ROOT_DIR}
cp ./config.sh ${OUTPUT_DIR}


measure_bandwidth(){
    case ${BW_TOOL} in
        "perf")
            timeout 9s numactl -C 0 /home/lt/environment/pcm-202307/build/bin/pcm-memory 5  >>${BW_TOOL_OUTPUT_FILE} 2>&1
            ;;
        "likwid")
            { ${BW_TOOL_PATH} -f -c ${BW_TOOL_CORES} -O -g ${BW_TOOL_COUNTERS} -S ${BW_TOOL_SAMPLE_TIME} ; } >>${BW_TOOL_OUTPUT_FILE} 2>&1
            ;;
        "vtune")
            # TODO: Make the following command fully configurable
            # TODO: Does Vtune support sampling mode similar to stetoscope mode in likwid? (this avoids using sleep)
            ;;
        "CUSTOM")
            { ${BW_TOOL_CUSTOM_CMD} ; } >>${BW_TOOL_OUTPUT_FILE} 2>&1
            ;;
        *)
            echo "  ERROR: ${BW_TOOL} not supported as a bandwidth measurement tool."
    esac
    echo "  Bandwidth measured."
}


case ${TASK_TYPE} in
    "bw-lat"|"lat-cdf-bw-vary"|"lat-cdf-rw-vary"|"rd-percentage-bw")
        if [ $TASK_TYPE = "lat-cdf-rw-vary" ] || [ $TASK_TYPE = "rd-percentage-bw" ] && [ ${#PAUSES} -gt 1 ]; then
            echo "pauses shoud have only one value"
            exit 1
        fi
        if [ $TASK_TYPE = "lat-cdf-bw-vary" ] && [ ${RWRATIO_MIN} -ne ${RWRATIO_MAX} ]; then
            echo "read ratios shoud have only one value"
            exit 1
        fi
        for ((point_rep=1; point_rep<=${POINT_REPS}; point_rep+=1)); do
            for ((rd_percentage=RWRATIO_MIN; rd_percentage<=RWRATIO_MAX; rd_percentage+=RWRATIO_STEP)); do
                for pause in ${PAUSES}; do

                        export POINT_REP
                        export rd_percentage
                        export pause
                        
                        echo "*********** Iteration: rd_percentage=${rd_percentage} pause=${pause} rep=${point_rep}"
                        sh submit_main.job
                    
                done
            done
        done
        ;;
    "thread-bw")
#################################
# Main loop for task 'thread-bw'#
#################################
        for ((point_rep=1; point_rep<=${POINT_REPS}; point_rep+=1)); do
            for ((rd_percentage=RWRATIO_MIN; rd_percentage<=RWRATIO_MAX; rd_percentage+=RWRATIO_STEP)); do
                echo "Measuring bandwidth with rd_percentage = ${rd_percentage}"
                thread=0
                for VARIABLE in ${STREAM_CORE_LIST}; do
                    ((thread++))
                    export STREAM_LOG_FILE=${OUTPUT_DIR_LOG}/stream_${rd_percentage}_thread_${thread}.log
                    export BW_TOOL_OUTPUT_FILE=${OUTPUT_DIR_BW}/bw_${BW_TOOL}_${rd_percentage}_thread_${thread}.txt
                    echo "*********** Iteration: rd_percentage=${rd_percentage} core_id=${VARIABLE} rep=${point_rep}"
                    # launch stream
                    numactl -C ${VARIABLE} --interleave ${MEM_BIND_NUMA} ${STREAM_DIR}/stream_mpi.x -r ${rd_percentage} -p 0 -m ${STREAM_ACCESS_MODE}\
                    -w ${STREAM_WRITE_MODE} -n ${STREAM_RANDOM_RANGE} -s ${STREAM_STRIDE_LENGTH} -b ${STREAM_ACCESS_SIZE}>>${STREAM_LOG_FILE} 2>&1 &
                    export STREAM_PID=$!
                    echo "  Stream launched."
                    # Wait for bandwidth to stabilize
                    sleep ${TIME_STREAM_STABILIZE}

                    # measuring bandwidth
                    bw_meas_rep=1
                    while [ $bw_meas_rep -le $BW_MEAS_REPS ]; do
                        measure_bandwidth
                        echo "measure_bandwidth $bw_meas_rep successfully!"
                        bw_meas_rep=$((bw_meas_rep+1))
                    done

                done

                # terminate stream
                sleep 2s
                pkill stream_mpi.x

                echo "*********** Done executing iteration of rd_percentage ${rd_percentage}."
            done
        done
        ;;
    "thread-bw-instr")
#################################
# Main loop for task 'thread-bw-instr'#
#################################
        INSTRUCTION_LIST="${INSTRUCTION_LIST:-load store ntstore}"
        echo "Processing instruction: ${INSTRUCTION_LIST}"
        for ((point_rep=1; point_rep<=${POINT_REPS}; point_rep+=1)); do
            # instruction_list="load store nt-store"
            # rd_percentage_list=(100 0 0)    # load, store, nt-store
            # stream_write_mode_list=(0 0 1)  # load, store, nt-store
            i=0
            for instruction in $INSTRUCTION_LIST; do
                case "$instruction" in
                    load)
                        STREAM_WRITE_MODE=0
                        rd_percentage=100
                        ;;
                    store)
                        STREAM_WRITE_MODE=0
                        rd_percentage=0
                        ;;
                    ntstore)
                        STREAM_WRITE_MODE=1
                        rd_percentage=0
                        ;;
                    clwb)
                        STREAM_WRITE_MODE=2
                        rd_percentage=0
                        ;;
                    clflush)
                        STREAM_WRITE_MODE=3
                        rd_percentage=0
                        ;;
                    clflushopt)
                        STREAM_WRITE_MODE=4
                        rd_percentage=0
                        ;;
                    *)
                        echo "Unknown instruction for ${instruction}, skip"
                        continue
                        ;;
                esac
                echo "Measuring bandwidth with instruction = ${instruction}, where rd_percentage = ${rd_percentage}, write mode = ${STREAM_WRITE_MODE}"
                thread=0
                for VARIABLE in ${STREAM_CORE_LIST}; do
                    ((thread++))
                    export STREAM_LOG_FILE=${OUTPUT_DIR_LOG}/stream_${instruction}_thread_${thread}.log
                    export BW_TOOL_OUTPUT_FILE=${OUTPUT_DIR_BW}/bw_${BW_TOOL}_${instruction}_thread_${thread}.txt
                    echo "*********** Iteration: instruction=${instruction} core_id=${VARIABLE} rep=${point_rep}"
                    # launch stream
                    numactl -C ${VARIABLE} --interleave ${MEM_BIND_NUMA} ${STREAM_DIR}/stream_mpi.x -r ${rd_percentage} -p 0 -m ${STREAM_ACCESS_MODE}\
                    -w ${STREAM_WRITE_MODE} -n ${STREAM_RANDOM_RANGE} -s ${STREAM_STRIDE_LENGTH} -b ${STREAM_ACCESS_SIZE}>>${STREAM_LOG_FILE} 2>&1 &
                    export STREAM_PID=$!
                    echo "  Stream launched."
                    # Wait for bandwidth to stabilize
                    sleep ${TIME_STREAM_STABILIZE}

                    # measuring bandwidth
                    bw_meas_rep=1
                    while [ $bw_meas_rep -le $BW_MEAS_REPS ]; do
                        measure_bandwidth
                        echo "measure_bandwidth $bw_meas_rep successfully!"
                        bw_meas_rep=$((bw_meas_rep+1))
                    done

                done

                i=$((i+1))
                # terminate stream
                sleep 2s
                pkill stream_mpi.x

                echo "*********** Done executing iteration of instruction = ${instruction}, where rd_percentage ${rd_percentage}, write mode ${STREAM_WRITE_MODE}."
            done
        done
        ;;
    *)
        echo "Task type ${TASK_TYPE} not supported. Use the default type."
        for ((point_rep=1; point_rep<=${POINT_REPS}; point_rep+=1)); do
            for ((rd_percentage=RWRATIO_MIN; rd_percentage<=RWRATIO_MAX; rd_percentage+=RWRATIO_STEP)); do
                for pause in ${PAUSES}; do

                        export POINT_REP
                        export rd_percentage
                        export pause
                        
                        echo "*********** Iteration: rd_percentage=${rd_percentage} pause=${pause} rep=${point_rep}"
                        sh submit_main.job

                done
            done
        done
        ;;
esac
