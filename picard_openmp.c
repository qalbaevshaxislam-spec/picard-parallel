// Метод Пикара для y' = x + y, y(0) = 1 на [0, 1], h = 0.001, 5 итераций.
// Интеграл вычисляется методом трапеций. Реализация: C & OpenMP.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <omp.h>

#define ITERATIONS 5

static double f(double x, double y) {
    return x + y;
}

int main(void) {
    const double x_start = 0.0, y_init = 1.0, x_end = 1.0;
    const double h = 0.001;
    const int n_steps = (int)lround((x_end - x_start) / h);

    double *x      = malloc((n_steps + 1) * sizeof(double));
    double *g      = malloc((n_steps + 1) * sizeof(double));
    double *y_curr = malloc((n_steps + 1) * sizeof(double));
    double *y_next = malloc((n_steps + 1) * sizeof(double));

    for (int i = 0; i <= n_steps; i++) {
        x[i] = x_start + i * h;
        y_curr[i] = y_init;
        y_next[i] = y_init;
    }

    double start_time = omp_get_wtime();

    for (int it = 0; it < ITERATIONS; it++) {
        // Значения подынтегральной функции для текущего приближения
        for (int j = 0; j <= n_steps; j++) {
            g[j] = f(x[j], y_curr[j]);
        }

        // Параллельная часть: каждый узел i считается независимо.
        // schedule(static, 1) раздает узлы по кругу, так нагрузка
        // (длина внутреннего цикла растет с i) распределяется равномерно.
        #pragma omp parallel for schedule(static, 1)
        for (int i = 1; i <= n_steps; i++) {
            double integral = 0.0;
            for (int j = 0; j < i; j++) {
                integral += (g[j] + g[j + 1]) / 2.0 * h;
            }
            y_next[i] = y_init + integral;
        }

        // Следующее приближение становится текущим
        double *tmp = y_curr; y_curr = y_next; y_next = tmp;
    }

    double end_time = omp_get_wtime();

    printf("Время выполнения (OpenMP): %f секунд\n", end_time - start_time);
    printf("Значение y в точке x=%.1f: %f\n", x_end, y_curr[n_steps]);

    free(x); free(g); free(y_curr); free(y_next);
    return 0;
}
