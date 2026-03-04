CC = gcc
#CC = icc
MPICC = gcc
CFLAGS = -march=native -Wall
#CFLAGS += -fopenmp
LDFLAGS = -pthread -lrt
#CFLAGS += -no-multibyte-chars added to work around the error Catastrophic error: could not set locale "" to allow processing of multibyte characters

# MPI_LIB = -L$(I_MPI_ROOT)/lib
# MPI_INCLUDE = -I$(I_MPI_ROOT)/include

SRCDIR=src
BUILDDIR=build



PRG_SUFFIX=.x
TARGET=stream_mpi$(PRG_SUFFIX)

all: init $(TARGET)

init:
	mkdir -p $(BUILDDIR)

$(BUILDDIR)/nop.o: $(SRCDIR)/nop.c
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILDDIR)/utils_instr.o: $(SRCDIR)/utils_instr.c
	$(CC) $(CFLAGS) -Wno-unused-but-set-variable -O0 -c $< -o $@

$(BUILDDIR)/utils_seq.o: $(SRCDIR)/utils_seq.c
	$(CC) $(CFLAGS) -Wno-unused-but-set-variable -O0 -c $< -o $@

$(BUILDDIR)/utils_seq_ntst.o: $(SRCDIR)/utils_seq_ntst.c
	$(CC) $(CFLAGS) -Wno-unused-but-set-variable -O0 -c $< -o $@

$(BUILDDIR)/utils_seq_clwb.o: $(SRCDIR)/utils_seq_clwb.c
	$(CC) $(CFLAGS) -Wno-unused-but-set-variable -O0 -c $< -o $@

$(BUILDDIR)/utils_seq_flush.o: $(SRCDIR)/utils_seq_flush.c
	$(CC) $(CFLAGS) -Wno-unused-but-set-variable -O0 -c $< -o $@

$(BUILDDIR)/utils_seq_flushopt.o: $(SRCDIR)/utils_seq_flushopt.c
	$(CC) $(CFLAGS) -Wno-unused-but-set-variable -O0 -c $< -o $@

$(BUILDDIR)/utils_rand.o: $(SRCDIR)/utils_rand.c
	$(CC) $(CFLAGS) -Wno-unused-but-set-variable -O0 -c $< -o $@

$(BUILDDIR)/utils_stride.o: $(SRCDIR)/utils_stride.c
	$(CC) $(CFLAGS) -Wno-unused-but-set-variable -O0 -c $< -o $@

$(BUILDDIR)/stream_mpi_c.o: $(SRCDIR)/stream_mpi.c
	$(MPICC) $(CFLAGS) $(MPI_INCLUDE) -O3 -c $< -o $@

$(TARGET): $(BUILDDIR)/nop.o $(BUILDDIR)/utils_instr.o \
		$(BUILDDIR)/utils_seq.o $(BUILDDIR)/utils_seq_ntst.o $(BUILDDIR)/utils_seq_clwb.o $(BUILDDIR)/utils_seq_flush.o $(BUILDDIR)/utils_seq_flushopt.o \
		$(BUILDDIR)/utils_rand.o $(BUILDDIR)/utils_stride.o $(BUILDDIR)/stream_mpi_c.o
	$(MPICC) $(CFLAGS) $(MPI_INCLUDE) $(MPI_LIB) -O3 $(LDFLAGS) $^ -o $@

clean:
	rm -f $(BUILDDIR)/*.o *.x

