#include "sum.h"
#include <stddef.h>

int Sum(const struct SumArgs *args) {
  int sum = 0;
  for (int i = args->begin; i < args->end; i++) {
    sum += args->array[i];
  }
  return sum;
}

void *ThreadSum(void *args) {
  struct SumArgs *sum_args = (struct SumArgs *)args;
  // Безопасное приведение через size_t (или intptr_t), чтобы избежать ворнингов компилятора
  return (void *)(size_t)Sum(sum_args);
}
