
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <string.h>
#include <pthread.h>

#include "shell.h"

/* Shared Background Jobs */
Job jobs[MAX_JOBS];
int job_count = 0;
int monitor_running = 1;

/* Shared Command History */
char history[MAX_HISTORY][COMMAND_SIZE];
int history_count = 0;

/* Mutexes */
pthread_mutex_t jobs_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t history_mutex = PTHREAD_MUTEX_INITIALIZER;

/* FCFS Queue */
QueueNode *queue_front = NULL;
QueueNode *queue_rear = NULL;

pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;

int main()
{
    pthread_t monitor_thread;
    pthread_t history_thread;

    printf("Mini Shell PID: %d\n", getpid());
    printf("Mini Shell Parent PID: %d\n", getppid());

    /* Create background job monitoring thread */
    if (pthread_create(&monitor_thread, NULL, monitor_jobs, NULL) != 0)
    {
        fprintf(stderr, "Failed to create monitor thread\n");
        return 1;
    }

    char line[COMMAND_SIZE];
    char cwd[COMMAND_SIZE];

    char **args = NULL;

    while (1)
    {
        /* Display current working directory */
        if (getcwd(cwd, sizeof(cwd)) != NULL)
        {
            printf("%s$ ", cwd);
            fflush(stdout);
        }

        /* Read command */
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            printf("\n");
            break;
        }

        line[strcspn(line, "\n")] = '\0';

        if (line[0] == '\0')
        {
            continue;
        }

        /* Save command in history */
        add_history(line);

        /* Parse command using dynamic memory allocation */
        int count = parse_line(line, &args);

        if (count > 0)
        {
            int result = execute(args);

            /* Free allocated argument memory */
            free_args(args);
            args = NULL;

            if (result == 0)
            {
                break;
            }
        }
        else if (count == 0)
        {
            free_args(args);
            args = NULL;
        }
    }

    /* Free remaining queued commands */
    free_queue();

    /* Stop background job monitoring */
    pthread_mutex_lock(&jobs_mutex);
    monitor_running = 0;
    pthread_mutex_unlock(&jobs_mutex);

    pthread_join(monitor_thread, NULL);

    /* Create history thread */
    if (pthread_create(&history_thread, NULL, history_worker, NULL) != 0)
    {
        fprintf(stderr, "Failed to create history thread\n");
        return 1;
    }

    pthread_join(history_thread, NULL);

    return 0;
}

