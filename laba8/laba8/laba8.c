#define _CRT_SECURE_NO_WARNINGS
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

static int readInt(int min, int max, int *value)
{
    char input[64];
    char *end;

    fflush(stdout);
    if (scanf("%63s", input) != 1 || strlen(input) == sizeof(input) - 1) {
        return 0;
    }

    errno = 0;
    long number = strtol(input, &end, 10);
    if (errno == ERANGE || end == input || *end != '\0' ||
        number < min || number > max) {
        return 0;
    }

    *value = (int)number;
    return 1;
}

static int readProbability(double *probability)
{
    char input[64];
    char *end;

    printf("Введите вероятность появления ребра (от 0 до 100 %%): ");
    fflush(stdout);
    if (scanf("%63s", input) != 1 || strlen(input) == sizeof(input) - 1) {
        return 0;
    }

    char *comma = strchr(input, ',');
    if (comma != NULL) {
        *comma = '.';
    }
    double percent = strtod(input, &end);
    if (end == input || *end != '\0' || !(percent >= 0.0 && percent <= 100.0)) {
        return 0;
    }

    *probability = percent / 100.0;
    return 1;
}

static int *allocateMatrix(int n)
{
    if ((size_t)n > SIZE_MAX / sizeof(int) / (size_t)n) {
        return NULL;
    }

    return calloc((size_t)n * n, sizeof(int));
}

static int edgeExists(double probability)
{
    return rand() / (RAND_MAX + 1.0) < probability;
}

static void generateMatrix(int *matrix, int n, double probability)
{
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            int edge = edgeExists(probability);
            matrix[(size_t)i * n + j] = edge;
            matrix[(size_t)j * n + i] = edge;
        }
    }
}

static void BFS(const int *matrix, int n, int start, int *visited, int *queue)
{
    int head = 0;
    int tail = 0;
    queue[tail++] = start;
    visited[start] = 1;

    while (head < tail) {
        int vertex = queue[head++];
        printf("%d ", vertex + 1);

        const int *row = matrix + (size_t)vertex * n;
        for (int i = 0; i < n; ++i) {
            if (row[i] == 1 && !visited[i]) {
                queue[tail++] = i;
                visited[i] = 1;
            }
        }
    }
}

static int graphTraversal(const int *matrix, int n, int start)
{
    int *visited = calloc(n, sizeof(int));
    int *queue = malloc((size_t)n * sizeof(int));

    if (visited == NULL || queue == NULL) {
        puts("Ошибка выделения памяти.");
        free(visited);
        free(queue);
        return 0;
    }

    puts("Обход графа в ширину:");
    BFS(matrix, n, start, visited, queue);
    for (int i = 0; i < n; ++i) {
        if (!visited[i]) {
            BFS(matrix, n, i, visited, queue);
        }
    }
    putchar('\n');

    free(visited);
    free(queue);
    return 1;
}

int main(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    srand((unsigned int)time(NULL));

    int n;
    printf("Введите количество вершин графа: ");
    if (!readInt(1, INT_MAX, &n)) {
        puts("Ошибка: введите положительное целое количество вершин.");
        return 1;
    }

    double probability;
    if (!readProbability(&probability)) {
        puts("Ошибка: вероятность должна быть от 0 до 100 %.");
        return 1;
    }

    int *matrix = allocateMatrix(n);
    if (matrix == NULL) {
        puts("Ошибка выделения памяти.");
        return 1;
    }

    generateMatrix(matrix, n, probability);
    puts("Матрица смежности графа:");
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            printf("%d ", matrix[(size_t)i * n + j]);
        }
        putchar('\n');
    }

    int start;
    printf("Введите начальную вершину (от 1 до %d): ", n);
    if (!readInt(1, n, &start)) {
        puts("Ошибка: неверная начальная вершина.");
        free(matrix);
        return 1;
    }

    int success = graphTraversal(matrix, n, start - 1);
    free(matrix);
    return success ? 0 : 1;
}
