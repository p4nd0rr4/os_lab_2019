#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char **argv) {
    // Проверяем, что нам передали аргументы (seed и array_size)
    if (argc < 3) {
        printf("Usage: %s <seed> <array_size>\n", argv[0]);
        return 1;
    }

    pid_t pid = fork();

    if (pid < 0) {
        perror("Fork failed");
        return 1;
    }

    if (pid == 0) {
        // --- Дочерний процесс ---
        // Заменяем текущий процесс программой ./sequential_min_max
        // Передаем ей имя программы, seed (argv[1]) и array_size (argv[2])
        // Список аргументов обязательно должен заканчиваться NULL
        execl("./sequential_min_max", "./sequential_min_max", argv[1], argv[2], NULL);

        // Если execl выполнился успешно, этот код никогда не вызовется.
        // Если вызвался — значит произошла ошибка.
        perror("Exec failed");
        exit(1);
    } else {
        // --- Родительский процесс ---
        int status;
        wait(&status); // Ждем завершения работы нашей sequential_min_max
        
        if (WIFEXITED(status)) {
            printf("Child process exited with code %d\n", WEXITSTATUS(status));
        }
    }

    return 0;
}
