// Метод Пикара для y' = x + y, y(0) = 1 на [0, 1], 5 итераций, интеграл методом трапеций.
// C & MPI, версия для больших сеток: число интервалов сетки задается аргументом
// (по умолчанию 1000, что соответствует h = 0.001). Узлы сетки распределены между
// процессами блоками, интегралы считаются префиксными суммами: O(n) вместо O(n^2).
// Запуск: mpirun -np P ./picard_mpi_large 10000000
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <mpi.h>

#define ITERATIONS 5

static double f(double x, double y) {
    return x + y;
}

int main(int argc, char **argv) {
    int rank, size;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    const double x_start = 0.0, y_init = 1.0, x_end = 1.0;
    const long n_steps = (argc > 1) ? atol(argv[1]) : 1000;   // число интервалов
    if (n_steps < size) {
        if (rank == 0) fprintf(stderr, "Число интервалов должно быть не меньше числа процессов\n");
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    const double h = (x_end - x_start) / n_steps;

    // Узлы 0..n_steps делятся на непрерывные блоки по процессам
    const long n_nodes = n_steps + 1;
    const long base = n_nodes / size, rem = n_nodes % size;
    const long cnt = base + (rank < rem ? 1 : 0);              // сколько узлов у процесса
    const long lo  = rank * base + (rank < rem ? rank : rem);  // номер первого узла процесса

    double *g      = malloc(cnt * sizeof(double));
    double *y_curr = malloc(cnt * sizeof(double));
    double *y_next = malloc(cnt * sizeof(double));
    for (long i = 0; i < cnt; i++) {
        y_curr[i] = y_init;
        y_next[i] = y_init;
    }

    const int left  = (rank > 0)        ? rank - 1 : MPI_PROC_NULL;
    const int right = (rank < size - 1) ? rank + 1 : MPI_PROC_NULL;
    // Число интервалов, начинающихся в узлах процесса (узел x = 1 нового интервала не начинает)
    const long n_int = (lo + cnt - 1 == n_steps) ? cnt - 1 : cnt;

    MPI_Barrier(MPI_COMM_WORLD);
    double start_time = MPI_Wtime();

    for (int it = 0; it < ITERATIONS; it++) {
        for (long i = 0; i < cnt; i++) {
            g[i] = f(x_start + (lo + i) * h, y_curr[i]);
        }
        // Для последнего интервала блока нужно g первого узла правого соседа
        double g_next = 0.0;
        MPI_Sendrecv(&g[0], 1, MPI_DOUBLE, left, 0,
                     &g_next, 1, MPI_DOUBLE, right, 0,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        double local_sum = 0.0;
        for (long i = 0; i < n_int; i++) {
            double g_right = (i + 1 < cnt) ? g[i + 1] : g_next;
            local_sum += (g[i] + g_right) / 2.0 * h;
        }

        // Сумма площадей всех блоков слева от нашего
        double offset = 0.0;
        MPI_Exscan(&local_sum, &offset, 1, MPI_DOUBLE, MPI_SUM, MPI_COMM_WORLD);
        if (rank == 0) offset = 0.0;   // на нулевом процессе результат Exscan не определен

        // y в узле = y0 + интеграл от 0 до узла
        double running = offset;
        for (long i = 0; i < cnt; i++) {
            y_next[i] = y_init + running;
            if (i < n_int) {
                double g_right = (i + 1 < cnt) ? g[i + 1] : g_next;
                running += (g[i] + g_right) / 2.0 * h;
            }
        }

        double *tmp = y_curr; y_curr = y_next; y_next = tmp;
    }

    double elapsed = MPI_Wtime() - start_time;
    double elapsed_max;
    MPI_Reduce(&elapsed, &elapsed_max, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    // Значение в точке x = 1 хранит последний процесс
    double y_local = (rank == size - 1) ? y_curr[cnt - 1] : 0.0;
    double y_end;
    MPI_Reduce(&y_local, &y_end, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        printf("Число интервалов сетки: %ld, процессов: %d\n", n_steps, size);
        printf("Время выполнения (C MPI large): %f секунд\n", elapsed_max);
        printf("Значение y в точке x=%.1f: %.10f\n", x_end, y_end);
    }

    free(g); free(y_curr); free(y_next);
    MPI_Finalize();
    return 0;
}
