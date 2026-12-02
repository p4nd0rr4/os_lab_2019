#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "revert_string.h"

int main(int argc, char *argv[]) /*argc - количество аргументов
которые передали (2 потому что включает имя програмы), argv - 
массив строк (аргументов командной строки)*/
{
	if (argc != 2) /*Защита от неправильного ввода*/
	{
		printf("Usage: %s string_to_revert\n", argv[0]);
		return -1;
	}

	char *reverted_str = malloc(sizeof(char) * (strlen(argv[1]) + 1));
	strcpy(reverted_str, argv[1]); /*Копируем исходный аргумент
	 в выделенную память, чтобы его не изменять*/

	RevertString(reverted_str);

	printf("Reverted: %s\n", reverted_str);
	free(reverted_str);
	return 0;
}

