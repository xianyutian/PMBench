CC=g++
TARGET=ptr_chase
TARGET_ARRAYGEN=arraygen
SHELL := /bin/bash # added by hong

# Architectural details
cache_line_size = 64

# Benchmark configuration
array_size = $(shell bc <<< $${PTRCHASE_ARRAY_SIZE}) # using calculator to improve number readability
instructions = ${PTRCHASE_NUM_INSTRUCTIONS}
interval = ${PTRCHASE_INTERVAL}
# Compute derived parameters
array_elems:=$(shell bc <<< "$(array_size) / $(cache_line_size)")
CFLAGS = -DARRAY_ELEMS=$(array_elems) -DCHASE_INTERVAL=$(interval) -DTSC_FREQ_GHZ=${CPU_FREQ}

ifeq ($(PTRCHASE_OUTPUT_CDF), true)
    CFLAGS += -DOUTPUT_CDF
endif

ifdef LAT_MAX_BUCKET
	CFLAGS += -DNUM_RECORDS=${LAT_MAX_BUCKET}
endif

all: ptr_chase array
echo "PTRCHASE_ARRAY_SIZE: $(PTRCHASE_ARRAY_SIZE)"
echo "PTRCHASE_NUM_INSTRUCTIONS: $(PTRCHASE_NUM_INSTRUCTIONS)"
echo "PTRCHASE_INTERVAL: $(PTRCHASE_INTERVAL)"
echo "PTRCHASE_OUTPUT_CDF: $(PTRCHASE_OUTPUT_CDF)"
# -lnuma: 链接 libnuma 库
ptr_chase: ptr_chase.c
	$(CC) -O0  $(CFLAGS) -o ptr_chase ptr_chase.c -lnuma

arraygen: arraygen.c
	$(CC) -O3 -DARRAY_ELEMS=$(array_elems) -o $(TARGET_ARRAYGEN) arraygen.c

array: arraygen
	./$(TARGET_ARRAYGEN)

clean:
	rm -f $(TARGET) $(TARGET_ARRAYGEN)

fullclean: clean
	rm -f array.dat

.PHONY: all array clean fullclean

# test vars added by hong
print-vars:
	@echo "PTRCHASE_ARRAY_SIZE: $(PTRCHASE_ARRAY_SIZE)"
	@echo "PTRCHASE_NUM_INSTRUCTIONS: $(PTRCHASE_NUM_INSTRUCTIONS)"
	@echo "PTRCHASE_INTERVAL: $(PTRCHASE_INTERVAL)"
	@echo "cache_line_size: $(cache_line_size)"
	@echo "array_size: $(array_size)"
	@echo "array_elems: $(array_elems)"
