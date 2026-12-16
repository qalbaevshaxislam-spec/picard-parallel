#!/bin/bash
# Сборка. Перед запуском: module load mpi/openmpi/4.1.6/gcc/11
set -e
gcc -O2 -fopenmp -o picard_openmp picard_openmp.c -lm
gcc -O2 -std=gnu99 -pthread -o picard_pthreads picard_pthreads.c -lm
mpicc -O2 -o picard_mpi_c picard_mpi.c -lm
mpicc -O2 -o picard_mpi_large picard_mpi_large.c -lm
echo "Сборка завершена"
