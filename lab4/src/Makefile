# Компилятор и флаги
CC = gcc
CFLAGS = -Wall -Wextra -std=c11

# Путь к исходникам третьей лабораторной
LAB3_PATH = ../../lab3/src

# Цель по умолчанию — теперь собирает ВСЕ три программы
all: parallel_min_max process_memory psum

# === БЛОК ЗАДАНИЙ 1 И 3 ===

# Сборка parallel_min_max
parallel_min_max: $(LAB3_PATH)/parallel_min_max.c $(LAB3_PATH)/find_min_max.c $(LAB3_PATH)/utils.c
	$(CC) $(CFLAGS) $(LAB3_PATH)/parallel_min_max.c $(LAB3_PATH)/find_min_max.c $(LAB3_PATH)/utils.c -o parallel_min_max -I$(LAB3_PATH)

# Сборка process_memory
process_memory: process_memory.c
	$(CC) $(CFLAGS) process_memory.c -o process_memory


# === БЛОК ЗАДАНИЙ 5 И 6 (НОВОЕ) ===

# 1. Компилируем объектный файл для библиотеки суммирования
sum.o: sum.c sum.h
	$(CC) $(CFLAGS) -c sum.c -o sum.o

# 2. Упаковываем в статическую библиотеку libsum.a
libsum.a: sum.o
	ar rcs libsum.a sum.o

# 3. Компилируем utils.o из третьей лабы
utils.o: $(LAB3_PATH)/utils.c $(LAB3_PATH)/utils.h
	$(CC) $(CFLAGS) -c $(LAB3_PATH)/utils.c -o utils.o -I$(LAB3_PATH)

# 4. Собираем финальную программу параллельного суммирования
psum: parallel_sum.c utils.o libsum.a
	$(CC) $(CFLAGS) parallel_sum.c utils.o -L. -lsum -lpthread -o psum -I$(LAB3_PATH)


# === ОЧИСТКА ===
clean:
	rm -f parallel_min_max process_memory psum *.o *.a
