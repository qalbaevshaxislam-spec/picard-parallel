// Метод Пикара для y' = x + y, y(0) = 1 на [0, 1], h = 0.001, 5 итераций.
// Интеграл вычисляется методом трапеций. Реализация: C & MPI.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
    const double h = 0.001;
    const int n_steps = (int)lround((x_end - x_start) / h);

    double *x       = malloc((n_steps + 1) * sizeof(double));
    double *g       = malloc((n_steps + 1) * sizeof(double));
    double *y_curr  = malloc((n_steps + 1) * sizeof(double));
    double *y_local = malloc((n_steps + 1) * sizeof(double));

    for (int i = 0; i <= n_steps; i++) {
        x[i] = x_start + i * h;
        y_curr[i] = y_init;
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double start_time = MPI_Wtime();

    for (int it = 0; it < ITERATIONS; it++) {
        // Значения подынтегральной функции (дешево, считает каждый процесс)
        for (int j = 0; j <= n_steps; j++) {
            g[j] = f(x[j], y_curr[j]);
        }

        // Каждый процесс считает только свои узлы: rank+1, rank+1+size, ...
        // Остальные элементы остаются нулевыми.
        memset(y_local, 0, (n_steps + 1) * sizeof(double));
        for (int i = rank + 1; i <= n_steps; i += size) {
            double integral = 0.0;
            for (int j = 0; j < i; j++) {
                integral += (g[j] + g[j + 1]) / 2.0 * h;
            }
            y_local[i] = y_init + integral;
        }

        // Склеиваем части: в каждом узле ровно один процесс дал ненулевое
        // значение, поэтому сумма равна искомому значению.
        MPI_Allreduce(y_local, y_curr, n_steps + 1, MPI_DOUBLE, MPI_SUM,
                      MPI_COMM_WORLD);
        y_curr[0] = y_init;
    }

    double elapsed = MPI_Wtime() - start_time;
    double elapsed_max;
    // Берем время самого медленного процесса
    MPI_Reduce(&elapsed, &elapsed_max, 1, MPI_DOUBLE, MPI_MAX, 0,
               MPI_COMM_WORLD);

    if (rank == 0) {
        printf("Время выполнения (C MPI): %f секунд\n", elapsed_max);
        printf("Значение y в точке x=%.1f: %f\n", x_end, y_curr[n_steps]);
    }

    free(x); free(g); free(y_curr); free(y_local);
    MPI_Finalize();
    return 0;
}
