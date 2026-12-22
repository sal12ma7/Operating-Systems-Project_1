
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include "shell.h"

/* Add a command to the FCFS queue */
int enqueue_job(const char *command)
{
    QueueNode *new_node = malloc(sizeof(QueueNode));

    if (new_node == NULL)
    {
        perror("malloc");
        return 0;
    }

    new_node->command = strdup(command);

    if (new_node->command == NULL)
    {
        perror("strdup");
        free(new_node);
        return 0;
    }

    new_node->next = NULL;

    pthread_mutex_lock(&queue_mutex);

    if (queue_rear == NULL)
    {
        queue_front = new_node;
        queue_rear = new_node;
    }
    else
    {
        queue_rear->next = new_node;
        queue_rear = new_node;
    }

    pthread_mutex_unlock(&queue_mutex);

    printf("Command added to FCFS queue: %s\n", command);

    return 1;
}

/* Remove the first command from the queue */
char *dequeue_job(void)
{
    pthread_mutex_lock(&queue_mutex);

    if (queue_front == NULL)
    {
        pthread_mutex_unlock(&queue_mutex);
        return NULL;
    }

    QueueNode *temp = queue_front;
    char *command = temp->command;

    queue_front = queue_front->next;

    if (queue_front == NULL)
    {
        queue_rear = NULL;
    }

    free(temp);

    pthread_mutex_unlock(&queue_mutex);

    return command;
}

/* Execute queued commands using FCFS */
int run_fcfs_queue(void)
{
    char *command;

    while ((command = dequeue_job()) != NULL)
    {
        printf("\n[FCFS Scheduler] Executing: %s\n", command);

        char *line = strdup(command);
        free(command);

        if (line == NULL)
        {
            perror("strdup");
            continue;
        }

        /* Dynamically allocate command arguments */
        char **args = NULL;

        int count = parse_line(line, &args);

        if (count > 0)
        {
            int result = execute(args);

            /* Free dynamically allocated memory */
            free_args(args);
            free(line);

            if (result == 0)
            {
                return 0;
            }
        }
        else if (count == 0)
        {
            free_args(args);
            free(line);
        }
        else
        {
            /* Parsing failed */
            free(line);
        }
    }

    printf("\n[FCFS Scheduler] Queue is empty.\n");

    return 1;
}

/* Free all remaining queue nodes */
void free_queue(void)
{
    pthread_mutex_lock(&queue_mutex);

    while (queue_front != NULL)
    {
        QueueNode *temp = queue_front;
        queue_front = queue_front->next;

        free(temp->command);
        free(temp);
    }

    queue_rear = NULL;

    pthread_mutex_unlock(&queue_mutex);
}

