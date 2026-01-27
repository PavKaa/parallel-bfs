#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <omp.h>
#include <locale.h>

#define DEFAULT_ARRAY_SIZE 32
#define GROW_KOEF 2
#define N 6

struct Vector {
    int* items;
    int currentIndex; // Индекс последнего вставленного элемента
    int elements; // Текущее количество элементов в массиве
    int capacity; // Общий размер массива элементов
};

void init_vector(struct Vector* vector) {
    vector->items = calloc(DEFAULT_ARRAY_SIZE, sizeof(int));

    if (vector->items == NULL) {
        printf("Ошибка при выделении массива элементов для вектора\n");
    }

    vector->elements = 0;
    vector->currentIndex = 0;
    vector->capacity = DEFAULT_ARRAY_SIZE;
}

void grow(struct Vector* vector) {
    if (vector->items == NULL) {
        printf("Вектор не был инициализирован, массив элементов имеет пустой указатель!\n");
        return;
    }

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
        if (vector->items[i] == value) {
            return true;
        }
    }
    
    return false;
}

void add_undirected_edge(struct Vector adjacencyList[], int src, int dest) {
    push_back(&adjacencyList[src], dest);
    push_back(&adjacencyList[dest], src);
}

void print_graph(struct Vector adjacencyList[], int size) {
    for (int i = 0; i < size; i++) {
        printf("Vertex %d: ", i);

        for (int j = 0; j < adjacencyList[i].elements; j++) {
            printf("%d ", adjacencyList[i].items[j]);
        }
        
        printf("\n");
    }
}

int write_to_file(struct Vector adjacencyList[], int size, char* filename) {
    FILE* file = fopen(filename, "w");

    if (file == NULL) {
        char buffer[100];
        int res = snprintf(buffer, 100, "Ошибка при создании файла %s\n", filename);

        perror(buffer);
        return 1;
    }

    fprintf(file, "%d\n", size);

    for (int i = 0; i < size; i++) {
        for (int j = 0; j < adjacencyList[i].elements; j++) {
            fprintf(file, "%d ", adjacencyList[i].items[j]);
        }
        
        fprintf(file, "\n");
    }

    return fclose(file);
}

void dispose(struct Vector* adjacencyList, int size) {
    for (int i = 0; i < size; i++) {
        if (adjacencyList[i].items != NULL) {
            free(adjacencyList[i].items);
        }
    }
}

void parallel_bfs(const struct Vector adjacencyList[], int size, int start) {
    int* distances = malloc(size * sizeof(int));
    distances[start] = 0;

    #pragma omp parallel for
    for (int i = 1; i < size; i++) {
        distances[i] = -1;
    }

    int* frontier = malloc(size * sizeof(int));
    int* nextFrontier = malloc(size * sizeof(int));
    int frontierSize = 0, nextFrontierSize = 0;

    frontier[0] = start;
    frontierSize = 1;

    clock_t startTime, endTime;
    double cpu_time_used;

    startTime = clock();

    while (frontierSize > 0) {
        nextFrontierSize = 0;

        #pragma omp parallel 
        {
            int* localNext = malloc(size * sizeof(int));
            int localCount = 0;
            
            #pragma omp for schedule(guided) 
            for (int i = 0; i < frontierSize; i++) {
                int u = frontier[i];
                int currentDistance = distances[u] + 1;

                for (int j = 0; j < adjacencyList[u].elements; j++) {
                    int v = adjacencyList[u].items[j];
                    
                    if (__sync_bool_compare_and_swap(&distances[v], -1, currentDistance)) {
                        localNext[localCount++] = v;
                    }
                }
            }

            #pragma omp critical
            {
                int startIdx = nextFrontierSize;
                nextFrontierSize += localCount;

                for (int i = 0; i < localCount; i++) {
                    nextFrontier[startIdx + i] = localNext[i];
                }
            }

            free(localNext);
        }
        
        int* temp = frontier;
        frontier = nextFrontier;
        nextFrontier = temp;
        frontierSize = nextFrontierSize;
    }

    endTime = clock();

    cpu_time_used = ((double)(endTime - startTime)) / CLOCKS_PER_SEC;
    int nthreads = omp_get_max_threads();

    printf("Elapsed time for distances finding in parallel mode (%i threads): %f seconds\n", nthreads, cpu_time_used);

    free(distances);
    free(frontier);
    free(nextFrontier);
}

struct Vector* generate_random_vector(int size, int sparseness) {
    if (sparseness < (size - 1)) {
        printf("Число ребер не может быть меньше числа вершин - 1: число ребер: %d, число вершин: %d\n", sparseness, size);
        return NULL;
    }

    int current_sparseness;
    struct Vector* adjacencyList = calloc(size, sizeof(struct Vector));
    
    init_vector(&adjacencyList[0]);

    current_sparseness = 0;

    #pragma omp for
    for (int i = 1; i < size; i++) {
        init_vector(&adjacencyList[i]);

        int random_vertex = (((unsigned int)rand() << 15) ^ rand()) % i;

        add_undirected_edge(adjacencyList, i, random_vertex);

        current_sparseness++;
    }

    int random_vertex_first, random_vertex_second;

    while(sparseness > current_sparseness) {
        random_vertex_first = (((unsigned int)rand() << 15) ^ rand()) % size;
        random_vertex_second = (((unsigned int)rand() << 15) ^ rand()) % size;

        if (random_vertex_first != random_vertex_second &&
            !contains_element(&adjacencyList[random_vertex_first], random_vertex_second)) {
            add_undirected_edge(adjacencyList, random_vertex_first, random_vertex_second);
            current_sparseness++;
        }
    }
    
    return adjacencyList;
}

int main() {
    // srand(time(NULL));
    omp_set_num_threads(48);
    char *locale = setlocale(LC_ALL, ".UTF8");

    int size = 1000000, sparseness = 3000000;

    struct Vector* adjacencyList = generate_random_vector(size, sparseness);

    // print_graph(adjacencyList, size);
    // write_to_file(adjacencyList, size, "graph.txt");

    parallel_bfs(adjacencyList, size, 0);

    dispose(adjacencyList, size);

    if (adjacencyList != NULL)
        free(adjacencyList);

    return 0;
}