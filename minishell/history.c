
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "shell.h"

void add_history(const char *command)
{
    pthread_mutex_lock(&history_mutex);

    if (history_count < MAX_HISTORY)
    {
        strncpy(history[history_count], command, COMMAND_SIZE - 1);
        history[history_count][COMMAND_SIZE - 1] = '\0';
        history_count++;
    }

    pthread_mutex_unlock(&history_mutex);
}


void *history_worker(void *arg)
{
    (void)arg;

    FILE *file = fopen("command_history.txt", "a");

    if (file == NULL)
    {
        perror("history file");
        return NULL;
    }

    pthread_mutex_lock(&history_mutex);

    for (int i = 0; i < history_count; i++)
    {
        fprintf(file, "%s\n", history[i]);
    }

    pthread_mutex_unlock(&history_mutex);

    fclose(file);

    return NULL;
}


