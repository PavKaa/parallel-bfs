#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <time.h>
#include <locale.h>

#define DEFAULT_ARRAY_SIZE 32
#define GROW_KOEF 2
#define THREADS_NUMBER 8

struct Vector {
    int* items;
    int currentIndex; // индекс следующего элемента
    int elements;     // количество элементов
    int capacity;     // размер массива
};

void init_vector(struct Vector* vector) {
    vector->items = calloc(DEFAULT_ARRAY_SIZE, sizeof(int));
    if (!vector->items) { printf("Ошибка выделения памяти\n"); exit(1); }
    vector->elements = 0;
    vector->currentIndex = 0;
    vector->capacity = DEFAULT_ARRAY_SIZE;
}

void grow(struct Vector* vector) {
    vector->capacity *= GROW_KOEF;
    vector->items = realloc(vector->items, vector->capacity * sizeof(int));
    if (!vector->items) { printf("Не удалось перевыделить память\n"); exit(1); }
}

void push_back(struct Vector* vector, int value) {
    if (vector->currentIndex == vector->capacity) grow(vector);
    vector->items[vector->currentIndex++] = value;
    vector->elements++;
}

bool contains_element(struct Vector* vector, int value) {
    for (int i = 0; i < vector->elements; i++)
        if (vector->items[i] == value) return true;
    return false;
}

void add_undirected_edge(struct Vector adjacencyList[], int src, int dest) {
    push_back(&adjacencyList[src], dest);
    push_back(&adjacencyList[dest], src);
}

typedef struct {
    const struct Vector* adjacencyList;
    int* frontier;
    int frontierSize;
    int* distances;
    int* localNext;
    int* localCount;
    int thread_id;
    int num_threads;
} ThreadData;

pthread_mutex_t frontier_mutex = PTHREAD_MUTEX_INITIALIZER;
int* nextFrontier;
int nextFrontierSize;

void* bfs_worker(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    int start = (data->frontierSize * data->thread_id) / data->num_threads;
    int end = (data->frontierSize * (data->thread_id + 1)) / data->num_threads;

    int localCount = 0;

    for (int i = start; i < end; i++) {
        int u = data->frontier[i];
        int currentDistance = data->distances[u] + 1;

        for (int j = 0; j < data->adjacencyList[u].elements; j++) {
            int v = data->adjacencyList[u].items[j];

            if (__sync_bool_compare_and_swap(&data->distances[v], -1, currentDistance)) {
                data->localNext[localCount++] = v;
            }
        }
    }

    pthread_mutex_lock(&frontier_mutex);
    for (int i = 0; i < localCount; i++)
        nextFrontier[nextFrontierSize++] = data->localNext[i];
    pthread_mutex_unlock(&frontier_mutex);

    *(data->localCount) = localCount;
    return NULL;
}

void parallel_bfs(const struct Vector adjacencyList[], int size, int start) {
    int* distances = malloc(size * sizeof(int));
    for (int i = 0; i < size; i++) distances[i] = -1;
    distances[start] = 0;

    int* frontier = malloc(size * sizeof(int));
    int* localNextArray[THREADS_NUMBER];
    int localCountArray[THREADS_NUMBER];
    frontier[0] = start;
    int frontierSize = 1;

    nextFrontier = malloc(size * sizeof(int));

    clock_t begin = clock();

    while (frontierSize > 0) {
        nextFrontierSize = 0;

        pthread_t threads[THREADS_NUMBER];
        ThreadData tdata[THREADS_NUMBER];

        for (int t = 0; t < THREADS_NUMBER; t++) {
            localNextArray[t] = malloc(size * sizeof(int));
            localCountArray[t] = 0;
            tdata[t].adjacencyList = adjacencyList;
            tdata[t].frontier = frontier;
            tdata[t].frontierSize = frontierSize;
            tdata[t].distances = distances;
            tdata[t].localNext = localNextArray[t];
            tdata[t].localCount = &localCountArray[t];
            tdata[t].thread_id = t;
            tdata[t].num_threads = THREADS_NUMBER;
            pthread_create(&threads[t], NULL, bfs_worker, &tdata[t]);
        }

        for (int t = 0; t < THREADS_NUMBER; t++) 
            pthread_join(threads[t], NULL);

        int* tmp = frontier;
        frontier = nextFrontier;
        nextFrontier = tmp;
        frontierSize = nextFrontierSize;

        for (int t = 0; t < THREADS_NUMBER; t++) 
            free(localNextArray[t]);
    }

    clock_t end = clock();
    double time_spent = (double)(end - begin) / CLOCKS_PER_SEC;
    printf("Elapsed time: %f seconds (%d threads)\n", time_spent, THREADS_NUMBER);

    free(distances);
    free(frontier);
    free(nextFrontier);
}

struct Vector* generate_random_vector(int size, int sparseness) {
    if (sparseness < size - 1) { printf("sparseness < size-1\n"); return NULL; }
    struct Vector* adjacencyList = calloc(size, sizeof(struct Vector));
    for (int i = 0; i < size; i++) init_vector(&adjacencyList[i]);

    int current_sparseness = 0;

    for (int i = 1; i < size; i++) {
        int rand_vertex = rand() % i;
        add_undirected_edge(adjacencyList, i, rand_vertex);
        current_sparseness++;
    }

    while (current_sparseness < sparseness) {
        int a = rand() % size;
        int b = rand() % size;
        if (a != b && !contains_element(&adjacencyList[a], b)) {
            add_undirected_edge(adjacencyList, a, b);
            current_sparseness++;
        }
    }

    return adjacencyList;
}

void dispose(struct Vector* adjacencyList, int size) {
    for (int i = 0; i < size; i++) free(adjacencyList[i].items);
}

int main() {
    // srand(time(NULL));

    char *locale = setlocale(LC_ALL, ".UTF8");

    int size = 1000000;
    int sparseness = 3000000;

    struct Vector* adjacencyList = generate_random_vector(size, sparseness);

    parallel_bfs(adjacencyList, size, 0);

    dispose(adjacencyList, size);
    free(adjacencyList);
    return 0;
}
