from mpi4py import MPI
import numpy as np
import random
import time

class Vector:
    def __init__(self):
        self.items = []

    def push_back(self, value):
        self.items.append(value)

    def contains(self, value):
        return value in self.items

    @property
    def elements(self):
        return len(self.items)


def add_undirected_edge(adjacency_list, src, dest):
    adjacency_list[src].push_back(dest)
    adjacency_list[dest].push_back(src)


def generate_random_graph(size, sparseness):
    if sparseness < size - 1:
        raise ValueError("Число ребер не может быть меньше числа вершин - 1")
    
    adjacency_list = [Vector() for _ in range(size)]
    
    current_sparseness = 0

    for i in range(1, size):
        random_vertex = random.randint(0, i - 1)
        add_undirected_edge(adjacency_list, i, random_vertex)
        current_sparseness += 1

    while current_sparseness < sparseness:
        u, v = random.randint(0, size - 1), random.randint(0, size - 1)
        if u != v and not adjacency_list[u].contains(v):
            add_undirected_edge(adjacency_list, u, v)
            current_sparseness += 1

    return adjacency_list


def mpi_bfs(adjacency_list, start, comm):
    rank = comm.Get_rank()
    size = len(adjacency_list)
    numprocs = comm.Get_size()

    distances = -np.ones(size, dtype=int)
    distances[start] = 0

    frontier = [start]

    if rank == 0:
        start_time = time.time()

    while frontier:
        local_next = []

        chunk_size = (len(frontier) + numprocs - 1) // numprocs
        start_idx = rank * chunk_size
        end_idx = min(start_idx + chunk_size, len(frontier))

        for i in range(start_idx, end_idx):
            u = frontier[i]
            current_distance = distances[u] + 1
            for v in adjacency_list[u].items:
                if distances[v] == -1:
                    distances[v] = current_distance
                    local_next.append(v)

        all_next = comm.gather(local_next, root=0)

        if rank == 0:
            new_frontier = []
            for lst in all_next:
                new_frontier.extend(lst)
        else:
            new_frontier = None

        new_frontier = comm.bcast(new_frontier, root=0)
        frontier = new_frontier

    if rank == 0:
        elapsed_time = time.time() - start_time
        print(f"Elapsed time for distances finding in parallel mode (MPI, {numprocs} processes): {elapsed_time:.4f} seconds")

    return distances


if __name__ == "__main__":
    comm = MPI.COMM_WORLD
    rank = comm.Get_rank()

    random.seed(42 + rank)

    size = 1000
    sparseness = 3000

    adjacency_list = generate_random_graph(size, sparseness)

    distances = mpi_bfs(adjacency_list, start=0, comm=comm)
