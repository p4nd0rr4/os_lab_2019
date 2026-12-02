#include "common.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <ctype.h>

#include <getopt.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <pthread.h>

struct Server {
    char ip[255];
    int port;
};

struct ServerArgs {
    struct Server server;
    uint64_t begin;
    uint64_t end;
    uint64_t mod;
    uint64_t result;
    bool success;
};

// Преобразование строки в uint64_t
bool ConvertStringToUI64(const char *str, uint64_t *val) {
    char *end = NULL;

    if (str == NULL || str[0] == '-' || str[0] == '\0')
        return false;

    errno = 0;
    unsigned long long i = strtoull(str, &end, 10);

    if (errno == ERANGE || end == str || *end != '\0')
        return false;

    *val = (uint64_t)i;
    return true;
}

// Чтение списка серверов из файла
struct Server *ReadServers(const char *filename,
                           unsigned int *servers_num) {
    FILE *file = fopen(filename, "r");

    if (file == NULL) {
        perror("Cannot open servers file");
        return NULL;
    }

    struct Server *servers = NULL;
    unsigned int count = 0;
    char line[512];

    while (fgets(line, sizeof(line), file) != NULL) {
        char *start = line;

        while (isspace((unsigned char)*start))
            start++;

        if (*start == '\0' || *start == '#')
            continue;

        char *end = start + strlen(start);

        while (end > start && isspace((unsigned char)end[-1]))
            *--end = '\0';

        char *separator = strrchr(start, ':');

        if (separator == NULL) {
            fprintf(stderr, "Invalid server address: %s\n", start);
            free(servers);
            fclose(file);
            return NULL;
        }

        *separator = '\0';

        if (strlen(start) == 0 || strlen(start) >= sizeof(servers[0].ip)) {
            fprintf(stderr, "Invalid server IP\n");
            free(servers);
            fclose(file);
            return NULL;
        }

        char *port_end = NULL;
        errno = 0;
        long port = strtol(separator + 1, &port_end, 10);

        if (errno != 0 || port_end == separator + 1 ||
            *port_end != '\0' || port < 1 || port > 65535) {
            fprintf(stderr, "Invalid server port\n");
            free(servers);
            fclose(file);
            return NULL;
        }

        struct Server *temp =
            realloc(servers, sizeof(struct Server) * (count + 1));

        if (temp == NULL) {
            fprintf(stderr, "Memory allocation failed\n");
            free(servers);
            fclose(file);
            return NULL;
        }

        servers = temp;

        strcpy(servers[count].ip, start);
        servers[count].port = (int)port;

        count++;
    }

    fclose(file);

    if (count == 0) {
        fprintf(stderr, "Servers file is empty\n");
        free(servers);
        return NULL;
    }

    *servers_num = count;
    return servers;
}


// Подключение к серверу и получение результата
void *ThreadServer(void *args) {
    struct ServerArgs *sargs = (struct ServerArgs *)args;

    sargs->success = false;

    struct addrinfo hints = {0};
    struct addrinfo *addresses = NULL;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    char port_str[16];
    snprintf(port_str, sizeof(port_str), "%d", sargs->server.port);

    int err = getaddrinfo(sargs->server.ip,
                          port_str,
                          &hints,
                          &addresses);

    if (err != 0) {
        fprintf(stderr, "getaddrinfo failed for %s: %s\n",
                sargs->server.ip, gai_strerror(err));
        return NULL;
    }

    int sck = -1;

    for (struct addrinfo *addr = addresses;
         addr != NULL;
         addr = addr->ai_next) {

        sck = socket(addr->ai_family,
                     addr->ai_socktype,
                     addr->ai_protocol);

        if (sck < 0)
            continue;

        if (connect(sck, addr->ai_addr, addr->ai_addrlen) == 0)
            break;

        close(sck);
        sck = -1;
    }

    freeaddrinfo(addresses);

    if (sck < 0) {
        fprintf(stderr, "Connection failed: %s:%d\n",
                sargs->server.ip, sargs->server.port);
        return NULL;
    }

    // Подготовка задания для сервера
    uint64_t task[3];

    task[0] = sargs->begin;
    task[1] = sargs->end;
    task[2] = sargs->mod;

    // Отправка задания
    if (SendAll(sck, task, sizeof(task)) < 0) {
        fprintf(stderr, "Send failed\n");
        close(sck);
        return NULL;
    }

    // Получение результата
    uint64_t response = 0;

    if (RecvAll(sck, &response, sizeof(response)) != 1) {
        fprintf(stderr, "Receive failed\n");
        close(sck);
        return NULL;
    }

    sargs->result = response;
    sargs->success = true;

    close(sck);

    return NULL;
}

int main(int argc, char **argv) {
    uint64_t k = 0;
    uint64_t mod = 0;
    char servers_file[255] = {'\0'};

    bool k_set = false;
    bool mod_set = false;
    bool servers_set = false;

    while (true) {
        static struct option options[] = {
            {"k", required_argument, 0, 0},
            {"mod", required_argument, 0, 0},
            {"servers", required_argument, 0, 0},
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
                k_set = ConvertStringToUI64(optarg, &k);
                if (!k_set) {
                    fprintf(stderr, "Invalid k value\n");
                    return 1;
                }
                break;

            case 1:
                mod_set = ConvertStringToUI64(optarg, &mod);
                if (!mod_set || mod == 0) {
                    fprintf(stderr, "Invalid mod value\n");
                    return 1;
                }
                break;

            case 2:
                if (strlen(optarg) >= sizeof(servers_file)) {
                    fprintf(stderr, "Servers file path is too long\n");
                    return 1;
                }

                strcpy(servers_file, optarg);
                servers_set = true;
                break;

            default:
                fprintf(stderr, "Unknown option\n");
                return 1;
            }
            break;

        case '?':
            fprintf(stderr, "Arguments error\n");
            return 1;

        default:
            fprintf(stderr, "getopt error\n");
            return 1;
        }
    }

    if (!k_set || !mod_set || !servers_set) {
        fprintf(stderr,
                "Using: %s --k 1000 --mod 5 --servers /path/to/file\n",
                argv[0]);
        return 1;
    }

    // Чтение серверов из файла
    unsigned int servers_num = 0;

    struct Server *servers =
        ReadServers(servers_file, &servers_num);

    if (servers == NULL)
        return 1;

    // Для 0! результат равен 1
    if (k == 0) {
        printf("answer: %llu\n",
               (unsigned long long)(1 % mod));
        free(servers);
        return 0;
    }

    // Не используем больше серверов, чем чисел в диапазоне
    unsigned int active_servers = servers_num;

    if (k < active_servers)
        active_servers = (unsigned int)k;

    pthread_t *threads =
        malloc(sizeof(pthread_t) * active_servers);

    struct ServerArgs *args =
        calloc(active_servers, sizeof(struct ServerArgs));

    if (threads == NULL || args == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        free(threads);
        free(args);
        free(servers);
        return 1;
    }

    // Распределение диапазона между серверами
    uint64_t part = k / active_servers;
    uint64_t remainder = k % active_servers;
    uint64_t current = 1;

    unsigned int created = 0;

    for (unsigned int i = 0; i < active_servers; i++) {
        uint64_t length = part + (i < remainder ? 1 : 0);

        args[i].server = servers[i];
        args[i].begin = current;
        args[i].end = current + length - 1;
        args[i].mod = mod;

        if (i + 1 < active_servers)
            current = args[i].end + 1;

        // Каждый сервер запускается в отдельном потоке
        if (pthread_create(&threads[i],
                           NULL,
                           ThreadServer,
                           (void *)&args[i]) != 0) {
            fprintf(stderr, "pthread_create failed\n");
            break;
        }

        created++;
    }

    // Ожидание завершения потоков и объединение результатов
    uint64_t answer = 1;
    bool calculation_ok = (created == active_servers);

    for (unsigned int i = 0; i < created; i++) {
        if (pthread_join(threads[i], NULL) != 0) {
            fprintf(stderr, "pthread_join failed\n");
            calculation_ok = false;
            continue;
        }

        if (!args[i].success) {
            calculation_ok = false;
            continue;
        }

        answer = MultModulo(answer, args[i].result, mod);
    }

    if (calculation_ok) {
        printf("answer: %llu\n",
               (unsigned long long)answer);
    } else {
        fprintf(stderr, "Calculation failed\n");
    }

    free(threads);
    free(args);
    free(servers);

    return calculation_ok ? 0 : 1;
}
