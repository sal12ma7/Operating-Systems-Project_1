#include <stdio.h>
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

int main()
{
    pthread_t monitor_thread;
    pthread_t history_thread;

    printf("Mini Shell PID: %d\n", getpid());
    printf("Mini Shell Parent PID: %d\n", getppid());

    if (pthread_create(&monitor_thread, NULL, monitor_jobs, NULL) != 0)
    {
        fprintf(stderr, "Failed to create monitor thread\n");
        return 1;
    }

    char line[COMMAND_SIZE];
    char cwd[COMMAND_SIZE];
    char *args[MAX_ARGS];

    while (1)
    {
        if (getcwd(cwd, sizeof(cwd)) != NULL)
        {
            printf("%s$ ", cwd);
            fflush(stdout);
        }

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

        add_history(line);

        int count = parse_line(line, args);

        if (count > 0)
        {
            if (execute(args) == 0)
            {
                break;
            }
        }
    }

    pthread_mutex_lock(&jobs_mutex);
    monitor_running = 0;
    pthread_mutex_unlock(&jobs_mutex);

    pthread_join(monitor_thread, NULL);

    if (pthread_create(&history_thread, NULL, history_worker, NULL) != 0)
    {
        fprintf(stderr, "Failed to create history thread\n");
        return 1;
    }

    pthread_join(history_thread, NULL);

    return 0;
}

