#include <getopt.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  int start;
  int end;
  int mod;
} ThreadArgs;

long long global_result = 1;
pthread_mutex_t mut = PTHREAD_MUTEX_INITIALIZER;

void *partial_factorial(void *args) {
  ThreadArgs *t_args = (ThreadArgs *)args;
  long long local_result = 1;

  for (int i = t_args->start; i <= t_args->end; i++) {
    local_result = (local_result * i) % t_args->mod;
  }

  // Критическая секция: обновляем общий результат
  pthread_mutex_lock(&mut);
  global_result = (global_result * local_result) % t_args->mod;
  pthread_mutex_unlock(&mut);

  return NULL;
}

int main(int argc, char **argv) {
  int k = -1;
  int pnum = -1;
  int mod = -1;

  // Разбор аргументов командной строки (-k, --pnum, --mod)
  while (true) {
    static struct option options[] = {
        {"k", required_argument, 0, 'k'},
        {"pnum", required_argument, 0, 'p'},
        {"mod", required_argument, 0, 'm'},
        {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "k:", options, &option_index);

    if (c == -1) break;

    switch (c) {
      case 'k':
        k = atoi(optarg);
        break;
      case 'p':
        pnum = atoi(optarg);
        break;
      case 'm':
        mod = atoi(optarg);
        break;
      default:
        fprintf(stderr, "Usage: %s -k <num> --pnum=<threads> --mod=<mod>\n", argv[0]);
        return 1;
    }
  }

  if (k < 0 || pnum <= 0 || mod <= 0) {
    fprintf(stderr, "Usage: %s -k <num>=0> --pnum=<threads>0> --mod=<mod>0>\n", argv[0]);
    return 1;
  }

  if (mod == 1) {
    printf("Result: 0\n");
    return 0;
  }

  pthread_t *threads = malloc(sizeof(pthread_t) * pnum);
  ThreadArgs *args = malloc(sizeof(ThreadArgs) * pnum);

  // Распределяем числа от 1 до k между потоками
  int chunk_size = k / pnum;
  int remainder = k % pnum;
  int current = 1;

  for (int i = 0; i < pnum; i++) {
    int count = chunk_size + (i < remainder ? 1 : 0);
    args[i].start = current;
    args[i].end = current + count - 1;
    args[i].mod = mod;
    current += count;

    if (pthread_create(&threads[i], NULL, partial_factorial, (void *)&args[i]) != 0) {
      perror("pthread_create");
      return 1;
    }
  }

  // Ожидаем завершения всех потоков
  for (int i = 0; i < pnum; i++) {
    if (pthread_join(threads[i], NULL) != 0) {
      perror("pthread_join");
      return 1;
    }
  }

  printf("Result: %lld\n", global_result % mod);

  free(threads);
  free(args);
  pthread_mutex_destroy(&mut);

  return 0;
}
