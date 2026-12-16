# Метод последовательных приближений Пикара (вариант 27)

Задача: y' = x + y, y(0) = 1, x в [0, 1], h = 0.001, 5 итераций, интеграл методом трапеций.
Точное решение y = 2e^x - x - 1, y(1) = 3.436564. Пятое приближение y5(1) = 2473/720 = 3.434722.

## Файлы
- picard_openmp.c, picard_pthreads.c, picard_mpi.c, picard_mpi.py: четыре реализации
- picard_mpi_large.c: C MPI для больших сеток (число интервалов задается аргументом, сложность O(n))
- build.sh: сборка; test_correct.sh: проверка корректности
- run_picard_*.sh: запуск и замеры; run_2nodes.sh: запуск на двух узлах

## Сборка и проверка
    module load mpi/openmpi/4.1.6/gcc/11
    bash build.sh
    ./test_correct.sh

## Запуск
    ./run_picard_omp.sh
    ./run_picard_pthreads.sh
    ./run_picard_c_mpi.sh 1 2 4 8 16 32

Python MPI (нужен Intel MPI, потому что mpi4py собран с ним):

    module purge
    module load python/3.8
    module load mpi/impi/2021.4.0
    ./run_picard_python_mpi.sh 1 2 4 8 16 32

## Два узла
    salloc -N 2 --exclusive -t 00:40:00 -p tornado
    ssh первый_узел_из_squeue
    module load mpi/openmpi/4.1.6/gcc/11
    cd ~/picard_v2
    bash run_2nodes.sh 64 112

## Результаты (время в секундах, y(1) = 3.434723 везде)
| Реализация | Лучший результат |
|---|---|
| OpenMP | 0.000649 (16 потоков) |
| C MPI | 0.000650 (8 процессов), 0.0125 (64, два узла) |
| Pthreads | 0.001599 (16 потоков) |
| Python MPI | 0.0601 (64 процесса, два узла), 1.5095 на 1 процессе |
