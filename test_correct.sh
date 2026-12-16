#!/bin/bash
# Набор тестов корректности (задание, п. 2).
# Эталон: пятое приближение Пикара y5(1) = 2473/720 = 3.434722...
# Допуск 1e-5 (трапеции с h = 0.001 дают отклонение порядка 1e-6).
# Точное решение y = 2e^x - x - 1, y(1) = 2e - 2 = 3.436564 отличается от y5(1)
# на 0.0018 из-за обрыва ряда Пикара после 5 итераций.
# MPI-тесты зависят от загруженного модуля: OpenMPI -> C MPI, Intel MPI -> Python MPI.
source "$(dirname "$0")/common.sh"
REF=3.434722
TOL=0.00001
FAILS=0

check() {
    local name="$1"; shift
    local out yv n
    out=$("$@" 2>/dev/null)
    n=$(echo "$out" | grep -c "Значение y")
    yv=$(echo "$out" | grep "Значение y" | awk '{print $NF}')
    if [ "$n" -eq 0 ]; then
        echo "FAIL  $name: нет результата"; FAILS=$((FAILS+1)); return
    fi
    if [ "$n" -gt 1 ]; then
        echo "FAIL  $name: результат выведен $n раз (процессы MPI не связаны между собой)"
        FAILS=$((FAILS+1)); return
    fi
    if awk "BEGIN{d=$yv-$REF; if(d<0)d=-d; exit !(d<$TOL)}"; then
        echo "PASS  $name: y(1) = $yv"
    else
        echo "FAIL  $name: y(1) = $yv (ожидалось $REF ± $TOL)"; FAILS=$((FAILS+1))
    fi
}

echo "Эталон y5(1) = $REF, допуск $TOL"
for T in 1 2 4 7; do
    check "OpenMP, $T потоков"   env OMP_NUM_THREADS=$T ./picard_openmp
    check "Pthreads, $T потоков" ./picard_pthreads $T
done
if [ "$MPI_KIND" = openmpi ]; then
    for P in 1 2 4 7; do
        check "C MPI (OpenMPI), $P процессов" mpirun $MPI_OPTS -np $P ./picard_mpi_c
    done
    echo "Python MPI не проверялся: для него нужен Intel MPI (mpi/impi/2021.4.0)"
elif [ "$MPI_KIND" = impi ]; then
    for P in 1 2 4 7; do
        check "Python MPI (Intel MPI), $P процессов" mpirun $MPI_OPTS -np $P python3 picard_mpi.py
    done
    echo "C MPI не проверялся: для него нужен OpenMPI (mpi/openmpi/4.1.6/gcc/11)"
else
    echo "mpirun не найден, MPI-тесты пропущены"
fi
[ $FAILS -eq 0 ] && echo "Все тесты пройдены" || echo "Провалено тестов: $FAILS"
