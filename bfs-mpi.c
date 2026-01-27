#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <mpi.h>
#include <locale.h>

#define DEFAULT_ARRAY_SIZE 32
#define GROW_KOEF 2

struct Vector {
    int* items;
    int currentIndex;
    int elements;
    int capacity;
};

void init_vector(struct Vector* vector) {
    vector->items = calloc(DEFAULT_ARRAY_SIZE, sizeof(int));
    vector->elements = 0;
    vector->currentIndex = 0;
    vector->capacity = DEFAULT_ARRAY_SIZE;
}

void grow(struct Vector* vector) {
    vector->capacity *= GROW_KOEF;
    vector->items = realloc(vector->items, vector->capacity * sizeof(int));
    if (vector->items == NULL) {
        printf("Не удалось перевыделить память\n");
        exit(1);
    }
}

void push_back(struct Vector* vector, int value) {
    if (vector->currentIndex == vector->capacity) {
        grow(vector);
    }
    vector->items[vector->currentIndex++] = value;
    vector->elements++;
}

bool contains_element(struct Vector* vector, int value) {
    for (int i = 0; i < vector->elements; i++) {
        if (vector->items[i] == value) return true;
    }
    return false;
}

void add_undirected_edge(struct Vector adjacencyList[], int src, int dest) {
    push_back(&adjacencyList[src], dest);
    push_back(&adjacencyList[dest], src);
}

void dispose(struct Vector* adjacencyList, int size) {
    for (int i = 0; i < size; i++) {
        if (adjacencyList[i].items != NULL) free(adjacencyList[i].items);
    }
}

void mpi_bfs(const struct Vector adjacencyList[], int size, int start, int rank, int numprocs) {
    int *distances = malloc(size * sizeof(int));
    for (int i = 0; i < size; i++) distances[i] = -1;
    distances[start] = 0;

    int *frontier = malloc(size * sizeof(int));
    int frontierSize = 1;
    frontier[0] = start;

    clock_t startTime = clock();

    while (frontierSize > 0) {
        int localNextSize = 0;
        int *localNext = malloc(size * sizeof(int));

        int chunk = (frontierSize + numprocs - 1) / numprocs;
        int startIdx = rank * chunk;
        int endIdx = startIdx + chunk;
        if (endIdx > frontierSize) endIdx = frontierSize;

        for (int i = startIdx; i < endIdx; i++) {
            int u = frontier[i];
            int currentDistance = distances[u] + 1;

            for (int j = 0; j < adjacencyList[u].elements; j++) {
                int v = adjacencyList[u].items[j];
                if (distances[v] == -1) {
                    distances[v] = currentDistance;
                    localNext[localNextSize++] = v;
                }
            }
        }

        int *recvCounts = NULL;
        int *displs = NULL;
        int totalNextSize = 0;

        if (rank == 0) {
            recvCounts = malloc(numprocs * sizeof(int));
        }

        MPI_Gather(&localNextSize, 1, MPI_INT, recvCounts, 1, MPI_INT, 0, MPI_COMM_WORLD);

        if (rank == 0) {
            displs = malloc(numprocs * sizeof(int));
            displs[0] = 0;
            for (int i = 1; i < numprocs; i++) {
                displs[i] = displs[i-1] + recvCounts[i-1];
            }
            totalNextSize = displs[numprocs-1] + recvCounts[numprocs-1];
        }

        int *nextFrontier = NULL;
        if (rank == 0) nextFrontier = malloc(totalNextSize * sizeof(int));

        MPI_Gatherv(localNext, localNextSize, MPI_INT,
                    nextFrontier, recvCounts, displs, MPI_INT,
                    0, MPI_COMM_WORLD);

        MPI_Bcast(&totalNextSize, 1, MPI_INT, 0, MPI_COMM_WORLD);
        if (rank != 0) nextFrontier = malloc(totalNextSize * sizeof(int));
        MPI_Bcast(nextFrontier, totalNextSize, MPI_INT, 0, MPI_COMM_WORLD);

        free(frontier);
        frontier = nextFrontier;
        frontierSize = totalNextSize;

        if (rank == 0) {
            free(recvCounts);
            free(displs);
        }
        free(localNext);
    }

    clock_t endTime = clock();
    double cpu_time_used = ((double)(endTime - startTime)) / CLOCKS_PER_SEC;

    if (rank == 0) {
        printf("Elapsed time for distances finding in parallel mode (MPI, %i processes): %f seconds\n", numprocs, cpu_time_used);
    }

    free(distances);
    free(frontier);
}

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rank, numprocs;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &numprocs);

    char *locale = setlocale(LC_ALL, ".UTF8");

    int size = 1000000;
    int sparseness = 3000000;

    struct Vector* adjacencyList = calloc(size, sizeof(struct Vector));
    for (int i = 0; i < size; i++) init_vector(&adjacencyList[i]);

    for (int i = 1; i < size; i++) {
        int random_vertex = rand() % i;
        add_undirected_edge(adjacencyList, i, random_vertex);
    }

    mpi_bfs(adjacencyList, size, 0, rank, numprocs);

    dispose(adjacencyList, size);
    free(adjacencyList);

    MPI_Finalize();
    return 0;
}