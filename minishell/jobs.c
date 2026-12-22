
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <pthread.h>
#include <errno.h>

#include "shell.h"

/* Save job information to a file */
void save_job_info(pid_t pid, const char *command,
                   const char *status)
{
    FILE *file = fopen("jobs.txt", "a");

    if (file == NULL)
    {
        perror("jobs file");
        return;
    }

    fprintf(file, "PID: %d | Command: %s | Status: %s\n",
            pid, command, status);

    fclose(file);
}

/* Add a background job */
void add_job(pid_t pid, const char *command)
{
    pthread_mutex_lock(&jobs_mutex);

    if (job_count < MAX_JOBS)
    {
        jobs[job_count].pid = pid;

        strncpy(jobs[job_count].command,
                command, COMMAND_SIZE - 1);

        jobs[job_count].command[COMMAND_SIZE - 1] = '\0';

        jobs[job_count].active = 1;

        save_job_info(pid, command, "RUNNING");

        job_count++;
    }
    else
    {
        printf("Maximum number of background jobs reached.\n");
    }

    pthread_mutex_unlock(&jobs_mutex);
}

/* Monitor background jobs */
void *monitor_jobs(void *arg)
{
    (void)arg;

    while (1)
    {
        pthread_mutex_lock(&jobs_mutex);

        if (!monitor_running)
        {
            pthread_mutex_unlock(&jobs_mutex);
            break;
        }

        for (int i = 0; i < job_count; i++)
        {
            if (jobs[i].active)
            {
                int status;

                pid_t result = waitpid(
                    jobs[i].pid,
                    &status,
                    WNOHANG
                );

                if (result > 0)
                {
                    jobs[i].active = 0;

                    save_job_info(
                        jobs[i].pid,
                        jobs[i].command,
                        "FINISHED"
                    );

                    printf("\n[Job finished] PID: %d | Command: %s\n",
                           jobs[i].pid,
                           jobs[i].command);
                }
                else if (result == -1 && errno != EINTR)
                {
                    jobs[i].active = 0;
                    perror("waitpid");
                }
            }
        }

        pthread_mutex_unlock(&jobs_mutex);

        sleep(1);
    }

    return NULL;
}


