#!/bin/bash
# Использование: ./run_picard_c_mpi.sh [числа процессов...]
# Требуется OpenMPI (программа собрана им):
#   module unload mpi/impi/2021.4.0
#   module load mpi/openmpi/4.1.6/gcc/11
source "$(dirname "$0")/common.sh"
if [ "$MPI_KIND" != openmpi ]; then
    echo "Загружен не OpenMPI (определено: $MPI_KIND). Выполните:"
    echo "  module unload mpi/impi/2021.4.0"
    echo "  module load mpi/openmpi/4.1.6/gcc/11"
    exit 1
fi
LIST=("$@"); [ ${#LIST[@]} -eq 0 ] && LIST=(1 2 4 8 16 32 64 112)
echo "=== Результаты C MPI (Picard Method) ==="
for P in "${LIST[@]}"; do
    bench "Процессов: $P" mpirun $MPI_OPTS -np $P ./picard_mpi_c
done
