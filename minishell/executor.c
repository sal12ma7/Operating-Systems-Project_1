
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

#include "shell.h"

/* Check if the command runs in background */
int is_background(char *args[])
{
    int i = 0;

    while (args[i] != NULL)
        i++;

    if (i > 0 && strcmp(args[i - 1], "&") == 0)
    {
        args[i - 1] = NULL;
        return 1;
    }

    return 0;
}

/* Execute built-in commands */
int execute_builtin(char *args[])
{
    /* Exit the shell */
    if (strcmp(args[0], "exit") == 0)
        return 0;

    /* Change current directory */
    if (strcmp(args[0], "cd") == 0)
    {
        if (args[1] == NULL)
            printf("cd: missing directory\n");
        else if (chdir(args[1]) == -1)
            perror("cd");

        return 1;
    }

    /* Terminate a process */
    if (strcmp(args[0], "kill") == 0)
    {
        if (args[1] == NULL)
        {
            printf("kill: missing PID\n");
        }
        else
        {
            pid_t pid = atoi(args[1]);

            if (kill(pid, SIGTERM) == -1)
                perror("kill");
            else
                printf("Signal sent to process %d\n", pid);
        }

        return 1;
    }

    /* Add a command to the FCFS queue */
    if (strcmp(args[0], "submit") == 0)
    {
        if (args[1] == NULL)
        {
            printf("Usage: submit <command>\n");
            return 1;
        }

        if (strcmp(args[1], "exit") == 0 ||
            strcmp(args[1], "cd") == 0 ||
            strcmp(args[1], "kill") == 0 ||
            strcmp(args[1], "submit") == 0 ||
            strcmp(args[1], "schedule") == 0)
        {
            printf("This built-in command cannot be submitted.\n");
            return 1;
        }

        char command[COMMAND_SIZE] = "";

        for (int i = 1; args[i] != NULL; i++)
        {
            if (i > 1)
                strncat(command, " ",
                        COMMAND_SIZE - strlen(command) - 1);

            strncat(command, args[i],
                    COMMAND_SIZE - strlen(command) - 1);
        }

        if (enqueue_job(command))
            printf("[FCFS Queue] Command submitted: %s\n", command);
        else
            printf("Failed to submit command.\n");

        return 1;
    }

    /* Start FCFS scheduling */
    if (strcmp(args[0], "schedule") == 0)
    {
        if (args[1] != NULL)
        {
            printf("Usage: schedule\n");
            return 1;
        }

        printf("\n[FCFS Scheduler] Starting...\n");

        return run_fcfs_queue();
    }

    return -1;
}

/* Execute a pipeline */
int execute_pipeline(char *args[])
{
    char *commands[MAX_ARGS][MAX_ARGS];
    pid_t pids[MAX_ARGS];

    int command_count = 0;
    int arg_count = 0;

    /* Split commands using | */
    for (int i = 0; args[i] != NULL; i++)
    {
        if (strcmp(args[i], "|") == 0)
        {
            if (arg_count == 0 || command_count >= MAX_ARGS - 1)
            {
                printf("Invalid pipeline\n");
                return 1;
            }

            commands[command_count][arg_count] = NULL;
            command_count++;
            arg_count = 0;
        }
        else
        {
            if (arg_count >= MAX_ARGS - 1)
            {
                printf("Too many arguments\n");
                return 1;
            }

            commands[command_count][arg_count] = args[i];
            arg_count++;
        }
    }

    if (arg_count == 0 || command_count >= MAX_ARGS)
    {
        printf("Invalid pipeline\n");
        return 1;
    }

    commands[command_count][arg_count] = NULL;
    command_count++;

    int previous_read = -1;
    int pipe_fd[2];

    for (int i = 0; i < command_count; i++)
    {
        if (i < command_count - 1)
        {
            if (pipe(pipe_fd) == -1)
            {
                perror("pipe");
                return 1;
            }
        }

        pid_t pid = fork();

        if (pid < 0)
        {
            perror("fork");

            if (previous_read != -1)
                close(previous_read);

            if (i < command_count - 1)
            {
                close(pipe_fd[0]);
                close(pipe_fd[1]);
            }

            for (int j = 0; j < i; j++)
                waitpid(pids[j], NULL, 0);

            return 1;
        }

        if (pid == 0)
        {
            if (previous_read != -1)
            {
                dup2(previous_read, STDIN_FILENO);
                close(previous_read);
            }

            if (i < command_count - 1)
            {
                close(pipe_fd[0]);
                dup2(pipe_fd[1], STDOUT_FILENO);
                close(pipe_fd[1]);
            }

            execvp(commands[i][0], commands[i]);

            perror("execvp");
            exit(1);
        }

        pids[i] = pid;

        if (previous_read != -1)
            close(previous_read);

        if (i < command_count - 1)
        {
            close(pipe_fd[1]);
            previous_read = pipe_fd[0];
        }
    }

    /* Wait for all pipeline processes */
    for (int i = 0; i < command_count; i++)
    {
        int status;

        if (waitpid(pids[i], &status, 0) == -1)
            perror("waitpid");
    }

    return 1;
}

/* Execute external commands and built-in commands */
int execute(char *args[])
{
    if (args == NULL || args[0] == NULL)
        return 1;

    /* Check background execution */
    int background = is_background(args);

    if (background &&
        (strcmp(args[0], "submit") == 0 ||
         strcmp(args[0], "schedule") == 0 ||
         strcmp(args[0], "exit") == 0 ||
         strcmp(args[0], "cd") == 0 ||
         strcmp(args[0], "kill") == 0))
    {
        printf("This built-in command cannot run in background.\n");
        return 1;
    }

    /* Check for pipeline */
    int has_pipe = 0;

    for (int i = 0; args[i] != NULL; i++)
    {
        if (strcmp(args[i], "|") == 0)
        {
            has_pipe = 1;
            break;
        }
    }

    if (has_pipe)
    {
        if (background)
        {
            printf("Background pipelines are not supported yet.\n");
            return 1;
        }

        return execute_pipeline(args);
    }

    /* Execute built-in commands */
    int result = execute_builtin(args);

    if (result != -1)
        return result;

    /* Create command string for job information */
    char command[COMMAND_SIZE] = "";

    for (int i = 0; args[i] != NULL; i++)
    {
        if (i > 0)
            strncat(command, " ",
                    COMMAND_SIZE - strlen(command) - 1);

        strncat(command, args[i],
                COMMAND_SIZE - strlen(command) - 1);
    }

    /* Create child process */
    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork");
    }
    else if (pid == 0)
    {
        printf("Child PID: %d\n", getpid());
        printf("Child Parent PID: %d\n", getppid());

        execvp(args[0], args);

        perror("execvp");
        exit(1);
    }
    else
    {
        printf("Process ID: %d\n", pid);

        if (background)
        {
            add_job(pid, command);
            printf("[Background Job] PID: %d\n", pid);
        }
        else
        {
            int status;

            if (waitpid(pid, &status, 0) == -1)
            {
                perror("waitpid");
            }
            else
            {
                if (WIFEXITED(status))
                {
                    printf("Process finished with exit code %d\n",
                           WEXITSTATUS(status));
                }
                else if (WIFSIGNALED(status))
                {
                    printf("Process terminated by signal %d\n",
                           WTERMSIG(status));
                }
            }
        }
    }

    return 1;
}

