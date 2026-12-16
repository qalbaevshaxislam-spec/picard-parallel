// Метод Пикара для y' = x + y, y(0) = 1 на [0, 1], h = 0.001, 5 итераций.
// Интеграл вычисляется методом трапеций. Реализация: C & Linux Pthreads.
// Число потоков передается аргументом: ./picard_pthreads 8
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>

#define ITERATIONS 5

static const double X_START = 0.0, Y_INIT = 1.0, X_END = 1.0, H = 0.001;

static int num_threads;
static int n_steps;
static double *x, *g, *y_curr, *y_next;
static pthread_barrier_t barrier;

static double f(double xv, double yv) {
    return xv + yv;
}

// Поток id обрабатывает узлы id, id + T, id + 2T, ... (циклическое
// распределение), чтобы нагрузка была равномерной.
static void *worker(void *arg) {
    int id = (int)(intptr_t)arg;

    for (int it = 0; it < ITERATIONS; it++) {
        // Этап 1: значения подынтегральной функции
        for (int j = id; j <= n_steps; j += num_threads) {
            g[j] = f(x[j], y_curr[j]);
        }
        pthread_barrier_wait(&barrier);

        // Этап 2: интегралы для своих узлов
        for (int i = id + 1; i <= n_steps; i += num_threads) {
            double integral = 0.0;
            for (int j = 0; j < i; j++) {
                integral += (g[j] + g[j + 1]) / 2.0 * H;
            }
            y_next[i] = Y_INIT + integral;
        }
        pthread_barrier_wait(&barrier);

        // Этап 3: один поток меняет местами текущее и следующее приближение
        if (id == 0) {
            double *tmp = y_curr; y_curr = y_next; y_next = tmp;
        }
        pthread_barrier_wait(&barrier);
    }
    return NULL;
}

int main(int argc, char **argv) {
    num_threads = (argc > 1) ? atoi(argv[1]) : 1;
    if (num_threads < 1) num_threads = 1;

    n_steps = (int)((X_END - X_START) / H + 0.5);
    x      = malloc((n_steps + 1) * sizeof(double));
    g      = malloc((n_steps + 1) * sizeof(double));
    y_curr = malloc((n_steps + 1) * sizeof(double));
    y_next = malloc((n_steps + 1) * sizeof(double));

    for (int i = 0; i <= n_steps; i++) {
        x[i] = X_START + i * H;
        y_curr[i] = Y_INIT;
        y_next[i] = Y_INIT;
    }

    pthread_t *threads = malloc(num_threads * sizeof(pthread_t));
    pthread_barrier_init(&barrier, NULL, num_threads);

    struct timespec t_start, t_end;
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    for (int i = 0; i < num_threads; i++) {
        pthread_create(&threads[i], NULL, worker, (void *)(intptr_t)i);
    }
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &t_end);
    double elapsed = (t_end.tv_sec - t_start.tv_sec) +
                     (t_end.tv_nsec - t_start.tv_nsec) / 1e9;

    printf("Время выполнения (Pthreads): %f секунд\n", elapsed);
    printf("Значение y в точке x=%.1f: %f\n", X_END, y_curr[n_steps]);

    pthread_barrier_destroy(&barrier);
    free(threads); free(x); free(g); free(y_curr); free(y_next);
    return 0;
}
