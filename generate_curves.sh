###################
# Post-processing #
###################
export ROOT_DIR="$(pwd)"

# If you need to process output from other directories, modify this variable.
export OUTPUT_DIR="${ROOT_DIR}/measuring"

CONFIG_FILE="${OUTPUT_DIR}/config.sh"
. "${CONFIG_FILE}"    # load configs

#####################
# Generating curves #
#####################
PROCESSING_DIR="${ROOT_DIR}/processing"
echo $TASK_TYPE
echo $MEM_TYPE
case ${TASK_TYPE} in
    "bw-lat")
        ${PROCESSING_DIR}/main_bw_lat.py ${OUTPUT_DIR}
        ;;
    "thread-bw")
        ${PROCESSING_DIR}/main_thread_bw.py ${OUTPUT_DIR}
        ;;
    "thread-bw-instr")
        ${PROCESSING_DIR}/main_thread_bw_instruction.py ${OUTPUT_DIR}
        ;;
    "lat-cdf-rw-vary")
        ${PROCESSING_DIR}/main_lat_cdf_rw.py ${OUTPUT_DIR}
        ;;
    "lat-cdf-bw-vary")
        ${PROCESSING_DIR}/main_lat_cdf_pause.py ${OUTPUT_DIR}
        ;;
    "rd-percentage-bw")
        ${PROCESSING_DIR}/main_rd_percentage_bw.py ${OUTPUT_DIR}
        ;;
    *)
        echo "Task type ${TASK_TYPE} not supported. Uses the default type: bw-lat"
        ${PROCESSING_DIR}/main_bw_lat.py ${OUTPUT_DIR}
        ;;
esac
