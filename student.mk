# Editable build and run settings. Uncomment or add assignments below.
#
# Build settings: CC, MPICC, NVCC, CPPFLAGS, CFLAGS, LDFLAGS, LDLIBS, NVCCFLAGS
#   Use += to extend the defaults, or = to replace them.
#   The defaults are:  CFLAGS = -O3 -Wall -pedantic   NVCCFLAGS = -O3
#   The Makefile adds -fopenmp for the OpenMP+MPI version and always appends
#   the flags that keep the results bit-reproducible (-ffp-contract=off
#   -fno-fast-math, --fmad=false), so they cannot be overridden from here.
#
#   CFLAGS += -march=native
#   CPPFLAGS += -DMY_OPTION=1
#   NVCCFLAGS += -arch=sm_80
#
# Only the standard libraries are allowed (C/C++ standard library, MPI, OpenMP,
# CUDA runtime): do not link any other library through LDFLAGS or LDLIBS.
#
# Command-line assignments take precedence, e.g. make CFLAGS="-O2 -Wall".
#
# OpenMP+MPI run configuration: number of MPI processes and OpenMP threads per
# process used by "make test" and by the grader (the grader reads them with
# "make print-run-config"). They must fit in the resources the grader
# allocates for this exercise (4 nodes).
MPI_RANKS = 4
OMP_THREADS = 4
