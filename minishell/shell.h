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

/* Functions */
int parse_line(char *line, char *args[]);
int execute(char *args[]);

void *monitor_jobs(void *arg);
void *history_worker(void *arg);

void add_job(pid_t pid, const char *command);
void add_history(const char *command);


#endif
