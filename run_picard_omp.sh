#!/bin/bash
# Использование: ./run_picard_omp.sh [числа потоков...]
source "$(dirname "$0")/common.sh"
LIST=("$@"); [ ${#LIST[@]} -eq 0 ] && LIST=(1 2 4 8 16 32 48)
echo "=== Результаты OpenMP (Picard Method) ==="
for T in "${LIST[@]}"; do
    bench "Потоков: $T" env OMP_NUM_THREADS=$T ./picard_openmp
done
