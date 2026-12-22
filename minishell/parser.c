
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell.h"

/* Parse command using dynamic memory allocation */
int parse_line(char *line, char ***args)
{
    int count = 0;
    int capacity = 4;

    *args = malloc(capacity * sizeof(char *));

    if (*args == NULL)
    {
        perror("malloc");
        return -1;
    }

    (*args)[0] = NULL;

    char *token = strtok(line, " \t\n");

    while (token != NULL)
    {
        if (count >= capacity - 1)
        {
            capacity *= 2;

            char **temp = realloc(
                *args,
                capacity * sizeof(char *)
            );

            if (temp == NULL)
            {
                perror("realloc");
                free_args(*args);
                *args = NULL;
                return -1;
            }

            *args = temp;
        }

        (*args)[count] = strdup(token);

        if ((*args)[count] == NULL)
        {
            perror("strdup");
            (*args)[count] = NULL;

            free_args(*args);
            *args = NULL;

            return -1;
        }

        count++;

        (*args)[count] = NULL;

        token = strtok(NULL, " \t\n");
    }

    return count;
}

/* Free dynamically allocated arguments */
void free_args(char **args)
{
    if (args == NULL)
        return;

    for (int i = 0; args[i] != NULL; i++)
    {
        free(args[i]);
    }

    free(args);
}

