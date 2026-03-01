import matplotlib.pyplot as plt

threads = [1, 2, 4, 8, 16, 32, 48, 64, 80, 96, 112]
elapsed = [0.85,  0.77,  0.41, 0.44, 0.50, 2.72, 1.43, 2.16, 3.81, 4.73, 4.70]

plt.plot(threads, elapsed, linewidth=2.0)
plt.xlabel('Количество процессов')
plt.ylabel('Время, секунд')
plt.title('Алгоритм BFS с MPI')

plt.grid(True)
plt.show()