#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <sys/time.h>
#include <pthread.h>

#include "sum.h" 
#include "utils.h" // ИСПРАВЛЕНО: Подключаем генератор из Лабы №3

int main(int argc, char **argv) {
  uint32_t threads_num = 0;
  uint32_t array_size = 0;
  uint32_t seed = 0;

  while (1) {
    int option_index = 0;
    static struct option long_options[] = {
        {"threads_num", required_argument, 0, 't'}, // ИСПРАВЛЕНО: добавили символы для надежности
        {"seed", required_argument, 0, 's'},
        {"array_size", required_argument, 0, 'a'},
        {0, 0, 0, 0}
    };

    int c = getopt_long(argc, argv, "t:s:a:", long_options, &option_index);
    if (c == -1) break;

    switch (c) {
      case 't':
        threads_num = atoi(optarg);
        break;
      case 's':
        seed = atoi(optarg);
        break;
      case 'a':
        array_size = atoi(optarg);
        break;
      default:
        printf("Invalid option\n");
        return 1;
    }
  }

  if (threads_num == 0 || seed == 0 || array_size == 0) {
    printf("Usage: %s --threads_num \"num\" --seed \"num\" --array_size \"num\"\n", argv[0]);
    return 1;
  }

  // Выделяем память и генерируем массив ДО замера времени
  int *array = malloc(sizeof(int) * array_size);
  GenerateArray(array, array_size, seed); // ИСПРАВЛЕНО: используем функцию из лабы 3

  pthread_t threads[threads_num];
  struct SumArgs args[threads_num];
  
  int chunk_size = array_size / threads_num;
  for (uint32_t i = 0; i < threads_num; i++) {
    args[i].array = array;
    args[i].begin = i * chunk_size;
    args[i].end = (i == threads_num - 1) ? array_size : (i + 1) * chunk_size;
  }

  // ИСПРАВЛЕНО: Начало замера времени СТРОГО перед созданием потоков
  struct timeval start_time;
  gettimeofday(&start_time, NULL);

  for (uint32_t i = 0; i < threads_num; i++) {
    if (pthread_create(&threads[i], NULL, ThreadSum, (void *)&args[i])) {
      printf("Error: pthread_create failed!\n");
      free(array);
      return 1;
    }
  }

  int total_sum = 0;
  for (uint32_t i = 0; i < threads_num; i++) {
    void *result; // ИСПРАВЛЕНО: Сначала принимаем результат как указатель (8 байт)
    pthread_join(threads[i], &result);
    total_sum += (int)(size_t)result; // ИСПРАВЛЕНО: Безопасно приводим к int
  }

  // ИСПРАВЛЕНО: Конец замера времени СТРОГО после завершения работы потоков
  struct timeval end_time;
  gettimeofday(&end_time, NULL);

  free(array);

  double elapsed_time = (end_time.tv_sec - start_time.tv_sec) * 1000.0;
  elapsed_time += (end_time.tv_usec - start_time.tv_usec) / 1000.0;

  printf("Total: %d\n", total_sum);
  printf("Elapsed time: %f milliseconds\n", elapsed_time);

  return 0;
}
