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

enum { MAX_WEIGHT = 10 };

static void generateMatrix(int *matrix, int n, int directed, int weighted, double probability)
{
    for (int i = 0; i < n; ++i) {
        for (int j = directed ? 0 : i + 1; j < n; ++j) {
            if (i == j || !edgeExists(probability)) {
                continue;
            }

            int weight = weighted ? 1 + rand() % MAX_WEIGHT : 1;
            matrix[(size_t)i * n + j] = weight;
            if (!directed) {
                matrix[(size_t)j * n + i] = weight;
            }
        }
    }
}

static void BFSD(const int *matrix, int n, int start, int *dist, int *queue, int *inQueue)
{
    for (int i = 0; i < n; ++i) {
        dist[i] = -1;
        inQueue[i] = 0;
    }

    int head = 0;
    int tail = 1 % n;
    int count = 1;
    queue[0] = start;
    inQueue[start] = 1;
    dist[start] = 0;

    while (count > 0) {
        int vertex = queue[head];
        head = (head + 1) % n;
        --count;
        inQueue[vertex] = 0;

        const int *row = matrix + (size_t)vertex * n;
        for (int i = 0; i < n; ++i) {
            if (row[i] == 0) {
                continue;
            }

            int candidate = dist[vertex] + row[i];
            if (dist[i] != -1 && candidate >= dist[i]) {
                continue;
            }

            // При меньшем весе пути обновляем расстояние и снова проверяем соседей.
            dist[i] = candidate;
            if (!inQueue[i]) {
                queue[tail] = i;
                tail = (tail + 1) % n;
                ++count;
                inQueue[i] = 1;
            }
        }
    }
}

static void printGraphCharacteristics(const int *eccentricities, int n)
{
    int radius = INT_MAX;
    int diameter = 0;
    for (int i = 0; i < n; ++i) {
        if (eccentricities[i] == -1) {
            puts("Есть недостижимые пары вершин. Радиус и диаметр не определены.");
            return;
        }

        if (eccentricities[i] < radius) {
            radius = eccentricities[i];
        }
        if (eccentricities[i] > diameter) {
            diameter = eccentricities[i];
        }
    }

    for (int i = 0; i < n; ++i) {
        printf("Эксцентриситет вершины %d: %d\n", i + 1, eccentricities[i]);
    }

    printf("Радиус графа: %d\n", radius);
    printf("Диаметр графа: %d\n", diameter);

    printf("Центральные вершины: ");
    for (int i = 0; i < n; ++i) {
        if (eccentricities[i] == radius) {
            printf("%d ", i + 1);
        }
    }

    printf("\nПериферийные вершины: ");
    for (int i = 0; i < n; ++i) {
        if (eccentricities[i] == diameter) {
            printf("%d ", i + 1);
        }
    }
    putchar('\n');
}

static int graphDistances(const int *matrix, int n, int start)
{
    int *dist = malloc((size_t)n * sizeof(int));
    int *queue = malloc((size_t)n * sizeof(int));
    int *inQueue = malloc((size_t)n * sizeof(int));
    int *eccentricities = malloc((size_t)n * sizeof(int));

    if (dist == NULL || queue == NULL || inQueue == NULL || eccentricities == NULL) {
        puts("Ошибка выделения памяти.");
        free(dist);
        free(queue);
        free(inQueue);
        free(eccentricities);
        return 0;
    }

    BFSD(matrix, n, start, dist, queue, inQueue);
    printf("Расстояния от вершины %d:\n", start + 1);
    for (int i = 0; i < n; ++i) {
        printf("До вершины %d: %d\n", i + 1, dist[i]);
    }

    puts("Матрица расстояний (-1 — пути нет):");
    printf("%6s", " ");
    for (int i = 0; i < n; ++i) {
        printf(" %6d", i + 1);
    }
    putchar('\n');

    for (int source = 0; source < n; ++source) {
        BFSD(matrix, n, source, dist, queue, inQueue);
        int maximum = 0;
        int allReachable = 1;

        printf("%6d", source + 1);
        for (int i = 0; i < n; ++i) {
            printf(" %6d", dist[i]);
            if (dist[i] == -1) {
                allReachable = 0;
            } else if (dist[i] > maximum) {
                maximum = dist[i];
            }
        }
        putchar('\n');

        eccentricities[source] = allReachable ? maximum : -1;
    }

    printGraphCharacteristics(eccentricities, n);

    free(dist);
    free(queue);
    free(inQueue);
    free(eccentricities);
    return 1;
}

static int runGraph(const char *title, int directed, int weighted)
{
    printf("\n%s\n", title);

    int n;
    printf("Введите количество вершин графа: ");
    if (!readInt(1, INT_MAX / MAX_WEIGHT, &n)) {
        puts("Ошибка: неверное количество вершин.");
        return 0;
    }

    double probability;
    if (!readProbability(&probability)) {
        puts("Ошибка: вероятность должна быть от 0 до 100 %.");
        return 0;
    }

    int *matrix = allocateMatrix(n);
    if (matrix == NULL) {
        puts("Ошибка выделения памяти.");
        return 0;
    }

    generateMatrix(matrix, n, directed, weighted, probability);
    puts("Матрица смежности графа:");
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            printf("%2d ", matrix[(size_t)i * n + j]);
        }
        putchar('\n');
    }

    int start;
    printf("Введите начальную вершину (от 1 до %d): ", n);
    if (!readInt(1, n, &start)) {
        puts("Ошибка: неверная начальная вершина.");
        free(matrix);
        return 0;
    }

    int success = graphDistances(matrix, n, start - 1);
    free(matrix);
    return success;
}

int main(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    srand((unsigned int)time(NULL));

    if (!runGraph("Неориентированный невзвешенный граф", 0, 0) ||
        !runGraph("Ориентированный невзвешенный граф", 1, 0) ||
        !runGraph("Ориентированный взвешенный граф", 1, 1) ||
        !runGraph("Неориентированный взвешенный граф", 0, 1)) {
        return 1;
    }

    return 0;
}
