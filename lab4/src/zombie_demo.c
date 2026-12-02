#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main() {
    pid_t child_pid = fork();

    if (child_pid < 0) {
        perror("Ошибка вызова fork");
        return 1;
    }

    if (child_pid == 0) {
        // Дочерний процесс завершает работу
        exit(0); 
    } else {
        // Родительский процесс
        printf("Создан дочерний процесс с PID: %d\n", child_pid);
        printf("Родительский процесс спит 60 секунд.\n");
        
        // Ожидание 60 секунд без вызова wait() для удержания статуса зомби
        sleep(60); 

        printf("Родительский процесс проснулся. Вызов wait() для очистки зомби.\n");
        wait(NULL); 

        printf("Зомби успешно очищен. Программа завершает работу.\n");
    }

    return 0;
}
