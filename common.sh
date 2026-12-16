#!/bin/bash
# Общие настройки и функция измерения для скриптов run_picard_*.sh

export LC_ALL=C                      # точка в качестве десятичного разделителя
REPS=${REPS:-5}                      # сколько раз повторять каждый запуск

# Определяем, какой mpirun загружен: openmpi, impi или none
detect_mpi() {
    local v
    v=$(mpirun --version 2>&1 | head -3)
    if echo "$v" | grep -qi "intel"; then echo impi
    elif echo "$v" | grep -qi "open mpi\|open-mpi"; then echo openmpi
    else echo none; fi
}
if command -v mpirun >/dev/null 2>&1; then MPI_KIND=$(detect_mpi); else MPI_KIND=none; fi

if [ "$MPI_KIND" = openmpi ]; then
    # Считать аппаратные потоки слотами, не привязывать процессы
    MPI_OPTS=${MPI_OPTS:---use-hwthread-cpus --bind-to none}
    # Не использовать устройство OpenFabrics (убирает предупреждение mlx5_0)
    export OMPI_MCA_btl=${OMPI_MCA_btl:-self,vader,tcp}
elif [ "$MPI_KIND" = impi ]; then
    MPI_OPTS=${MPI_OPTS:-}
    export I_MPI_PIN=0               # без привязки процессов к ядрам
fi

# bench "метка" команда [аргументы...]
# Запускает команду REPS раз, берет минимальное время и значение y(1).
bench() {
    local label="$1"; shift
    local best="" yval="" out t yv
    for r in $(seq 1 "$REPS"); do
        out=$("$@" 2>/dev/null)
        t=$(echo "$out" | grep "Время" | awk '{print $(NF-1)}')
        yv=$(echo "$out" | grep "Значение y" | awk '{print $NF}')
        if [ -z "$t" ]; then
            echo "$label -> ОШИБКА запуска: $*"
            return 1
        fi
        if [ -z "$best" ] || awk "BEGIN{exit !($t < $best)}"; then best=$t; fi
        yval=$yv
    done
    echo "$label -> Время выполнения: $best секунд, y(1) = $yval"
}
