
#ifndef SHELL_H
#define SHELL_H

#include <pthread.h>
#include <sys/types.h>

#define MAX_ARGS 100
#define MAX_JOBS 100
#define MAX_HISTORY 100
#define COMMAND_SIZE 1024

/* Background Job */
typedef struct
{
    pid_t pid;
    char command[COMMAND_SIZE];
    int active;
} Job;

/* Shared Data */
extern Job jobs[MAX_JOBS];
extern int job_count;
extern int monitor_running;

extern char history[MAX_HISTORY][COMMAND_SIZE];
extern int history_count;

/* Mutexes */
extern pthread_mutex_t jobs_mutex;
extern pthread_mutex_t history_mutex;

/* FCFS Job Queue */
typedef struct QueueNode
{
    char *command;
    struct QueueNode *next;
} QueueNode;

extern QueueNode *queue_front;
extern QueueNode *queue_rear;
extern pthread_mutex_t queue_mutex;

/* Command Functions */
int parse_line(char *line, char ***args);
void free_args(char **args);
int execute(char *args[]);

/* Background Job Functions */
void add_job(pid_t pid, const char *command);
void *monitor_jobs(void *arg);

/* History Functions */
void add_history(const char *command);
void *history_worker(void *arg);

/* Scheduler Functions */
int enqueue_job(const char *command);
char *dequeue_job(void);
int run_fcfs_queue(void);
void free_queue(void);

#endif

