#include "common.h"

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include <getopt.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <pthread.h>

struct FactorialArgs {
    uint64_t begin;
    uint64_t end;
    uint64_t mod;
};

// Вычисление факториала на заданном диапазоне
uint64_t Factorial(const struct FactorialArgs *args) {
    uint64_t ans = 1;

    if (args->begin > args->end)
        return ans;

    for (uint64_t i = args->begin; ; i++) {
        ans = MultModulo(ans, i, args->mod);

        if (i == args->end)
            break;
    }

    return ans;
}

// Функция, выполняемая отдельным потоком
void *ThreadFactorial(void *args) {
    struct FactorialArgs *fargs = (struct FactorialArgs *)args;

    uint64_t *result = malloc(sizeof(uint64_t));

    if (result == NULL)
        return NULL;

    *result = Factorial(fargs);

    return result;
}


int main(int argc, char **argv) {
    int tnum = -1;
    int port = -1;

    while (true) {
        static struct option options[] = {
            {"port", required_argument, 0, 0},
            {"tnum", required_argument, 0, 0},
            {0, 0, 0, 0}
        };

        int option_index = 0;

        int c = getopt_long(argc, argv, "", options, &option_index);

        if (c == -1)
            break;

        switch (c) {
        case 0:
            switch (option_index) {
            case 0:
                port = atoi(optarg);
                break;

            case 1:
                tnum = atoi(optarg);
                break;

            default:
                printf("Index %d is out of options\n", option_index);
            }
            break;

        case '?':
            printf("Unknown argument\n");
            return 1;

        default:
            fprintf(stderr, "getopt returned character code 0%o?\n", c);
        }
    }

    if (port < 1 || port > 65535 || tnum < 1) {
        fprintf(stderr,
                "Using: %s --port 20001 --tnum 4\n",
                argv[0]);
        return 1;
    }

    // Создание серверного сокета
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        fprintf(stderr, "Can not create server socket!\n");
        return 1;
    }

    struct sockaddr_in server = {0};

    server.sin_family = AF_INET;
    server.sin_port = htons((uint16_t)port);
    server.sin_addr.s_addr = htonl(INADDR_ANY);

    int opt_val = 1;

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt_val, sizeof(opt_val));

    // Привязка сокета к порту
    int err = bind(server_fd,
                   (struct sockaddr *)&server,
                   sizeof(server));

    if (err < 0) {
        fprintf(stderr, "Can not bind to socket!\n");
        close(server_fd);
        return 1;
    }

    // Ожидание подключений
    err = listen(server_fd, 128);

    if (err < 0) {
        fprintf(stderr, "Could not listen on socket\n");
        close(server_fd);
        return 1;
    }

    printf("Server listening at %d\n", port);

    while (true) {
        struct sockaddr_in client;
        socklen_t client_len = sizeof(client);

        int client_fd = accept(server_fd,
                               (struct sockaddr *)&client,
                               &client_len);

        if (client_fd < 0) {
            if (errno == EINTR)
                continue;

            fprintf(stderr, "Could not establish new connection\n");
            continue;
        }

        while (true) {
            uint64_t request[3];

            // Получаем begin, end и mod
            int read_result = RecvAll(client_fd,
                                      request,
                                      sizeof(request));

            if (read_result == 0)
                break;

            if (read_result < 0) {
                fprintf(stderr, "Client read failed\n");
                break;
            }

            uint64_t begin = request[0];
            uint64_t end = request[1];
            uint64_t mod = request[2];

            if (mod == 0 || begin > end) {
                fprintf(stderr, "Invalid calculation parameters\n");
                break;
            }

            fprintf(stdout, "Receive: %llu %llu %llu\n",
                    (unsigned long long)begin,
                    (unsigned long long)end,
                    (unsigned long long)mod);

            // Создание массивов потоков и аргументов
            pthread_t *threads = calloc(tnum, sizeof(pthread_t));
            struct FactorialArgs *args =
                calloc(tnum, sizeof(struct FactorialArgs));

            if (threads == NULL || args == NULL) {
                fprintf(stderr, "Memory allocation failed\n");
                free(threads);
                free(args);
                break;
            }

            // Распределение диапазона между потоками
            uint64_t count = end - begin + 1;
            uint64_t part = count / tnum;
            uint64_t remainder = count % tnum;
            uint64_t current = begin;

            int created = 0;

            for (int i = 0; i < tnum; i++) {
                uint64_t length =
                    part + ((uint64_t)i < remainder ? 1 : 0);

                args[i].mod = mod;

                if (length == 0) {
                    args[i].begin = 1;
                    args[i].end = 0;
                } else {
                    args[i].begin = current;
                    args[i].end = current + length - 1;
                    current = args[i].end + 1;
                }

                if (pthread_create(&threads[i],
                                   NULL,
                                   ThreadFactorial,
                                   (void *)&args[i]) != 0) {
                    fprintf(stderr, "pthread_create failed\n");
                    break;
                }

                created++;
            }

            // Объединение результатов потоков
            uint64_t total = 1;
            bool calculation_ok = (created == tnum);

            for (int i = 0; i < created; i++) {
                void *thread_result = NULL;

                if (pthread_join(threads[i], &thread_result) != 0) {
                    fprintf(stderr, "pthread_join failed\n");
                    calculation_ok = false;
                    continue;
                }

                if (thread_result == NULL) {
                    fprintf(stderr, "Thread calculation failed\n");
                    calculation_ok = false;
                    continue;
                }

                uint64_t result = *(uint64_t *)thread_result;

                free(thread_result);

                total = MultModulo(total, result, mod);
            }

            free(threads);
            free(args);

            if (!calculation_ok)
                break;

            printf("Total: %llu\n",
                   (unsigned long long)total);

            // Отправка результата клиенту
            if (SendAll(client_fd, &total, sizeof(total)) < 0) {
                fprintf(stderr, "Can't send data to client\n");
                break;
            }
        }

        shutdown(client_fd, SHUT_RDWR);
        close(client_fd);
    }

    close(server_fd);

    return 0;
}
