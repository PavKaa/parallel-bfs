import matplotlib.pyplot as plt

threads = [1, 2, 4, 8, 16, 32, 48]
elapsed = [0.51,  0.55,  0.57, 0.58, 0.77, 1.13, 1.52]

plt.plot(threads, elapsed, linewidth=2.0)
plt.xlabel('Количество потоков')
plt.ylabel('Время, секунд')
plt.title('Алгоритм BFS с MPI на pthreads')

plt.grid(True)
plt.show()