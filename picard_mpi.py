# Метод Пикара для y' = x + y, y(0) = 1 на [0, 1], h = 0.001, 5 итераций.
# Интеграл вычисляется методом трапеций. Реализация: Python & MPI (mpi4py).
from array import array

from mpi4py import MPI

comm = MPI.COMM_WORLD
rank = comm.Get_rank()
size = comm.Get_size()

ITERATIONS = 5


def f(x, y):
    return x + y


x_start, y_init, x_end = 0.0, 1.0, 1.0
h = 0.001
n_steps = int(round((x_end - x_start) / h))

x_vals = [x_start + i * h for i in range(n_steps + 1)]
# Для коллективных операций нужны буферы одного типа (double)
y_curr = array('d', [y_init] * (n_steps + 1))

comm.Barrier()
start_time = MPI.Wtime()

for it in range(ITERATIONS):
    # Значения подынтегральной функции (дешево, считает каждый процесс)
    g = [f(x_vals[j], y_curr[j]) for j in range(n_steps + 1)]

    # Каждый процесс считает только свои узлы: rank+1, rank+1+size, ...
    # Остальные элементы остаются нулевыми.
    y_local = array('d', [0.0] * (n_steps + 1))
    for i in range(rank + 1, n_steps + 1, size):
        integral = 0.0
        for j in range(i):
            integral += (g[j] + g[j + 1]) / 2.0 * h
        y_local[i] = y_init + integral

    # Склеиваем части: в каждом узле ровно один процесс дал ненулевое
    # значение, поэтому сумма равна искомому значению.
    comm.Allreduce(y_local, y_curr, op=MPI.SUM)
    y_curr[0] = y_init

elapsed = MPI.Wtime() - start_time
# Берем время самого медленного процесса
elapsed_max = comm.reduce(elapsed, op=MPI.MAX, root=0)

if rank == 0:
    print(f"Время выполнения (Python MPI): {elapsed_max:.6f} секунд")
    print(f"Значение y в точке x={x_end:.1f}: {y_curr[n_steps]:.6f}")
