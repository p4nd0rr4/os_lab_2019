
#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <stddef.h>

uint64_t MultModulo(uint64_t a, uint64_t b, uint64_t mod);

int RecvAll(int socket, void *buffer, size_t size);
int SendAll(int socket, const void *buffer, size_t size);

#endif
