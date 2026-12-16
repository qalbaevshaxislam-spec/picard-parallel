#!/bin/bash
# Запуск C MPI на двух выделенных узлах (внутри salloc -N 2, после ssh на первый узел).
# Использование: bash run_2nodes.sh 64 112
# Нужен загруженный модуль mpi/openmpi/4.1.6/gcc/11.
# После ssh на узел Open MPI не видит выделение Slurm, поэтому узлы задаются hostfile,
# а --prefix нужен, чтобы на втором узле нашелся orted.
NODES=$(scontrol show hostnames $(squeue -u "$USER" -h -o %N))
for n in $NODES; do echo "$n slots=56"; done > "$HOME/hosts.txt"
cat "$HOME/hosts.txt"
export MPI_OPTS="--prefix $(dirname $(dirname $(which mpirun))) --hostfile $HOME/hosts.txt --use-hwthread-cpus --bind-to none"
echo "Распределение процессов по узлам:"
mpirun $MPI_OPTS -np 112 hostname | sort | uniq -c
[ $# -eq 0 ] && set -- 64 112
"$(dirname "$0")/run_picard_c_mpi.sh" "$@"
