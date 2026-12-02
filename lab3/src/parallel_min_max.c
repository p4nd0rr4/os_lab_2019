#include <ctype.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>

#include <getopt.h>
#include <signal.h> 

#include "find_min_max.h"
#include "utils.h"

// Глобальные переменные для доступа из обработчика сигнала
pid_t *child_pids = NULL;
int pnum_global = 0;
volatile sig_atomic_t timeout_flag = 0; // Флаг фиксации таймаута

// Обработчик сигнала таймаута
v;
      }
    }
  }
}
oid kill_child_processes(int signum) {
  if (signum == SIGALRM) {
    timeout_flag = 1; // Устанавливаем флаг
    printf("\n[TIMEOUT] Время ожидания истекло! Отправка SIGKILL дочерним процессам...\n");
    for (int i = 0; i < pnum_global; i++) {
      if (child_pids[i] > 0) {
        kill(child_pids[i], SIGKILL)
int main(int argc, char **argv) {
  int seed = -1;
  int array_size = -1;
  int pnum = -1;
  int timeout = -1; 
  bool with_files = false;

  while (true) {
    int current_optind = optind ? optind : 1;

    // Привязываем опции к конкретным символам ('s','a','p','t','f') во избежание сдвигов индексов
    static struct option options[] = {{"seed", required_argument, 0, 's'},
                                      {"array_size", required_argument, 0, 'a'},
                                      {"pnum", required_argument, 0, 'p'},
                                      {"timeout", required_argument, 0, 't'}, 
                                      {"by_files", no_argument, 0, 'f'},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "s:a:p:t:f", options, &option_index);

    if (c == -1) break;

    switch (c) {
      case 's':
        seed = atoi(optarg);
        break;
      case 'a':
        array_size = atoi(optarg);
        break;
      case 'p':
        pnum = atoi(optarg);
        break;
      case 't':
        timeout = atoi(optarg); 
        break;
      case 'f':
        with_files = true;
        break;
      case '?':
        break;
      default:
        printf("getopt returned character code 0%o?\n", c);
    }
  }

  if (optind < argc) {
    printf("Has at least one no option argument\n");
    return 1;
  }

  if (seed == -1 || array_size == -1 || pnum == -1) {
    printf("Usage: %s --seed \"num\" --array_size \"num\" --pnum \"num\" [--timeout \"num\"]\n",
           argv[0]);
    return 1;
  }

  int *array = malloc(sizeof(int) * array_size);
  GenerateArray(array, array_size, seed);
  int active_child_processes = 0;

  child_pids = malloc(sizeof(pid_t) * pnum);
  pnum_global = pnum;

  // Инициализируем ОДИН pipe для всех процессов (как в лабе 3)
  int pipefd[2];
  if (!with_files) {
    if (pipe(pipefd) == -1) {
      perror("pipe");
      free(array);
      free(child_pids); 
      return 1;
    }
  }

  struct timeval start_time;
  gettimeofday(&start_time, NULL);

  unsigned int chunk_size = array_size / pnum;

  for (int i = 0; i < pnum; i++) {
    pid_t child_pid = fork();
    if (child_pid >= 0) {
      active_child_processes += 1;
      if (child_pid == 0) {
        // Дочерний процесс
        unsigned int begin = i * chunk_size;
        unsigned int end = (i == pnum - 1) ? array_size : (i + 1) * chunk_size;

        struct MinMax local_min_max = GetMinMax(array, begin, end);

        if (with_files) {
          char filename[64];
          sprintf(filename, "chunk_%d.txt", i);
          FILE *f = fopen(filename, "w");
          if (f == NULL) {
            perror("fopen child");
            exit(1);
          }
          fprintf(f, "%d %d\n", local_min_max.min, local_min_max.max);
          fclose(f);
        } else {
          close(pipefd[0]); 
          write(pipefd[1], &local_min_max, sizeof(struct MinMax));
          close(pipefd[1]);
        }
        free(array);
        free(child_pids); 
        return 0; 
      } else {
        child_pids[i] = child_pid;
      }
    } else {
      printf("Fork failed!\n");
      free(array);
      free(child_pids); 
      return 1;
    }
  }

  // Настройка таймаута
  if (timeout > 0) {
    signal(SIGALRM, kill_child_processes);
    alarm(timeout);
  }

  if (!with_files) {
    close(pipefd[1]); // Родитель закрывает pipe на запись
  }

  // НЕБЛОКИРУЮЩИЙ WAIT C WNOHANG
  // Опрашиваем процессы в цикле. Если процесс завершился, уменьшаем счётчик.
  while (active_child_processes > 0) {
    int status;
    pid_t pid = waitpid(-1, &status, WNOHANG);
    
    if (pid > 0) {
      // Какой-то из потомков успешно завершился (или был убит сигналом)
      active_child_processes--;
    } else if (pid == 0) {
      // Потомки ещё работают, ждем микросекунду, чтобы не грузить процессор на 100%
      usleep(10000); 
    } else {
      // Ошибка или больше нет потомков для ожидания
      break;
    }
  }

  // Отключаем будильник, если всё завершилось штатно
  if (timeout > 0) {
    alarm(0);
  }

  // КРИТИЧЕСКИЙ СЕГМЕНТ: Если сработал таймаут, данные считывать НЕЛЬЗЯ!
  if (timeout_flag) {
    printf("Программа аварийно завершена по таймауту.\n");
    free(array);
    free(child_pids);
    if (!with_files) close(pipefd[0]);
    return 1; 
  }

  // Если таймаута не было — спокойно собираем результаты
  struct MinMax min_max;
  min_max.min = INT_MAX;
  min_max.max = INT_MIN;

  for (int i = 0; i < pnum; i++) {
    int min = INT_MAX;
    int max = INT_MIN;

    if (with_files) {
      char filename[64];
      sprintf(filename, "chunk_%d.txt", i);
      FILE *f = fopen(filename, "r");
      if (f == NULL) {
        perror("fopen parent");
        free(array);
        free(child_pids); 
        return 1;
      }
      fscanf(f, "%d %d", &min, &max);
      fclose(f);
      remove(filename); 
    } else {
      struct MinMax child_min_max;
      read(pipefd[0], &child_min_max, sizeof(struct MinMax));
      min = child_min_max.min;
      max = child_min_max.max;
    }

    if (min < min_max.min) min_max.min = min;
    if (max > min_max.max) min_max.max = max;
  }

  if (!with_files) {
    close(pipefd[0]); 
  }

  struct timeval finish_time;
  gettimeofday(&finish_time, NULL);

  double elapsed_time = (finish_time.tv_sec - start_time.tv_sec) * 1000.0;
  elapsed_time += (finish_time.tv_usec - start_time.tv_usec) / 1000.0;

  free(array);
  free(child_pids); 

  printf("Min: %d\n", min_max.min);
  printf("Max: %d\n", min_max.max);
  printf("Elapsed time: %fms\n", elapsed_time);
  fflush(NULL);
  return 0;
}
