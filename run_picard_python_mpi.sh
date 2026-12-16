#!/bin/bash
# Использование: ./run_picard_python_mpi.sh [числа процессов...]
# Требуется Intel MPI (mpi4py на кластере собран с ним):
#   module unload mpi/openmpi/4.1.6/gcc/11
#   module load mpi/impi/2021.4.0
source "$(dirname "$0")/common.sh"
if [ "$MPI_KIND" != impi ]; then
    echo "Загружен не Intel MPI (определено: $MPI_KIND). Выполните:"
    echo "  module unload mpi/openmpi/4.1.6/gcc/11"
    echo "  module load mpi/impi/2021.4.0"
    exit 1
fi
LIST=("$@"); [ ${#LIST[@]} -eq 0 ] && LIST=(1 2 4 8 16 32 64 112)
echo "=== Результаты Python MPI (Picard Method) ==="
for P in "${LIST[@]}"; do
    bench "Процессов: $P" mpirun $MPI_OPTS -np $P $(command -v python3) picard_mpi.py
done
