# Lab 4 - Introduction to MPI
# Load the modules first:
#   module load MPICH/4.3.0-GCC-14.2.0
CC     = mpicc
CFLAGS = -O2 -Wall

PROGS = hello pingpong

all: $(PROGS)

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(PROGS)

.PHONY: all clean
