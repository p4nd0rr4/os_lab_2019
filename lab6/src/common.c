
#include "common.h"

#include <errno.h>
#include <sys/socket.h>

// Умножение двух чисел по модулю
uint64_t MultModulo(uint64_t a, uint64_t b, uint64_t mod) {
    uint64_t result = 0;
    a %= mod;

    while (b > 0) {
        if (b % 2 == 1) {
            result = (result >= mod - a)
                         ? result - (mod - a)
                         : result + a;
        }

        a = (a >= mod - a)
                ? a - (mod - a)
                : a + a;

        b /= 2;
    }

    return result;
}

// Получение данных целиком
int RecvAll(int socket, void *buffer, size_t size) {
    size_t received = 0;

    while (received < size) {
        ssize_t result = recv(socket,
                              (char *)buffer + received,
                              size - received, 0);

        if (result == 0)
            return received == 0 ? 0 : -1;

        if (result < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }

        received += result;
    }

    return 1;
}

// Отправка данных целиком
int SendAll(int socket, const void *buffer, size_t size) {
    size_t sent = 0;

    while (sent < size) {
        ssize_t result = send(socket,
                              (const char *)buffer + sent,
                              size - sent, 0);

        if (result < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }

        if (result == 0)
            return -1;

        sent += result;
    }

    return 0;
}
