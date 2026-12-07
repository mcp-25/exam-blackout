#
# Simulation of Power Grid Blackout
#
# Parallel computing (Degree in Computer Engineering)
# 2025/2026
#
# (c) 2025 Diego García-Álvarez, Arturo Gonzalez-Escribano
# Grupo GAMUVa, Trasgo, Universidad de Valladolid (Spain)
#
# PROTECTED FILE: do not modify. Customize the build in student.mk.
#

.DEFAULT_GOAL := help

# Compilers
CC = gcc
MPICC = mpicc
NVCC = nvcc

# Default build settings (customizable in student.mk)
CPPFLAGS =
CFLAGS = -O3 -Wall -pedantic
LDFLAGS =
LDLIBS = -lm
NVCCFLAGS = -O3
MPI_RANKS = 4
OMP_THREADS = 4

include student.mk

# Flags that keep the results bit-reproducible. They are always appended
# after the student flags, so that student.mk cannot override them.
REQUIRED_CFLAGS = -ffp-contract=off -fno-fast-math
REQUIRED_NVCCFLAGS = --fmad=false

# Student sources. They cannot be changed from student.mk; the command line can
# override them, e.g. to test a reference solution:
#   make -B ompmpi OMPMPI_SRC=student_ompmpi_solution.c
OMPMPI_SRC = student_ompmpi.c
CUDA_SRC = student_cuda.cu

# Headers shared by all programs
HEADERS = student.h model.h driver.h rng.h expf.h

# The CUDA version is built by default only when nvcc is available
HAVE_NVCC := $(shell command -v $(NVCC) >/dev/null 2>&1 && echo yes)
ALL_TARGETS = blackout.out blackout_ompmpi.out
ifeq ($(HAVE_NVCC),yes)
ALL_TARGETS += blackout_cuda.out
endif

help:
	@echo
	@echo "Simulation of Power Grid Blackout"
	@echo
	@echo "make blackout		Build the serial reference (blackout.out)"
	@echo "make ompmpi		Build the OpenMP+MPI version (blackout_ompmpi.out)"
	@echo "make cuda		Build the CUDA version (blackout_cuda.out)"
	@echo "make all		Build the serial reference, OpenMP+MPI and (if nvcc is found) CUDA"
	@echo
	@echo "make test		Check the OpenMP+MPI version (FULL=1 for the larger fixtures)"
	@echo "make test-cuda		Check the CUDA version (FULL=1 for the larger fixtures)"
	@echo "make print-run-config	Show the MPI ranks and OpenMP threads set in student.mk"
	@echo
	@echo "make debug		Serial reference with demo output for small grids (blackout_debug.out)"
	@echo "make animation		Serial reference that writes the animation data (blackout_animation.out)"
	@echo "make clean		Remove compiled programs"
	@echo

all: $(ALL_TARGETS)

# Serial reference
blackout.out: blackout.c $(HEADERS) Makefile student.mk
	$(CC) $(CPPFLAGS) $(CFLAGS) $(REQUIRED_CFLAGS) $(LDFLAGS) -o $@ $(filter %.c,$^) $(LDLIBS)

# OpenMP+MPI version
blackout_ompmpi.out: blackout_ompmpi.c $(OMPMPI_SRC) $(HEADERS) Makefile student.mk
	$(MPICC) $(CPPFLAGS) $(CFLAGS) -fopenmp $(REQUIRED_CFLAGS) $(LDFLAGS) -o $@ $(filter %.c,$^) $(LDLIBS)

# CUDA version
blackout_cuda.out: blackout_cuda.cu $(CUDA_SRC) $(HEADERS) Makefile student.mk
	$(NVCC) $(CPPFLAGS) $(NVCCFLAGS) $(REQUIRED_NVCCFLAGS) $(LDFLAGS) -o $@ $(filter %.cu,$^) $(LDLIBS)

blackout: blackout.out

ompmpi: blackout_ompmpi.out

cuda: blackout_cuda.out

# Debug and animation modes of the serial reference
blackout_debug.out: blackout.c $(HEADERS) Makefile student.mk
	$(CC) $(CPPFLAGS) -DDEBUG -g $(CFLAGS) $(REQUIRED_CFLAGS) $(LDFLAGS) -o $@ $(filter %.c,$^) $(LDLIBS)

blackout_animation.out: blackout.c $(HEADERS) Makefile student.mk
	$(CC) $(CPPFLAGS) -DDEBUG -DANIMATION -g $(CFLAGS) $(REQUIRED_CFLAGS) $(LDFLAGS) -o $@ $(filter %.c,$^) $(LDLIBS)

debug: blackout_debug.out

animation: blackout_animation.out

# Show the run configuration chosen in student.mk (one NAME=value per line)
print-run-config:
	@echo "MPI_RANKS=$(MPI_RANKS)"
	@echo "OMP_THREADS=$(OMP_THREADS)"

# FULL=1 enables the larger fixtures.
# MPIEXEC (environment) may override the MPI launcher, by default "mpirun -np $(MPI_RANKS)".
test: blackout_ompmpi.out
	FULL="$(FULL)" MPI_RANKS="$(MPI_RANKS)" OMP_THREADS="$(OMP_THREADS)" python3 test_smoke.py ompmpi

test-cuda: blackout_cuda.out
	FULL="$(FULL)" python3 test_smoke.py cuda

clean:
	rm -f blackout.out blackout_ompmpi.out blackout_cuda.out blackout_debug.out blackout_animation.out

.PHONY: help all blackout ompmpi cuda debug animation print-run-config test test-cuda clean
