#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include "pipelines.h"
#include "external_command.h"
#include "shell.h"

/*
 * Fonction pour exécuter une commande avec des pipes
 * cmd : tableau d'arguments
 * Retourne 0 si la commande a été exécutée avec succès, 1 sinon
 */
static int handle_single_redirection(char *file, int standard_fd)
{
    int fd;

    // Mode écrasement par défaut pour les pipelines
    fd = open(file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1)
    {
        perror("open");
        return -1;
    }

    if (dup2(fd, standard_fd) == -1)
    {
        perror("dup2");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

int execute_pipelines(char **cmd)
{
    int cmd_count = 1;
    for (int i = 0; cmd[i] != NULL; i++)
    {
        if (strcmp(cmd[i], "|") == 0)
        {
            cmd_count++;
        }
    }

    int pipes[cmd_count - 1][2];
    pid_t pids[cmd_count];
    int current_cmd = 0;
    int cmd_index = 0;

    // Create all pipes
    for (int i = 0; i < cmd_count - 1; i++)
    {
        if (pipe(pipes[i]) == -1)
        {
            perror("pipe");
            return 1;
        }
    }

    while (current_cmd < cmd_count)
    {
        char *args[BUFFER_SIZE];
        int arg_index = 0;

        // Extract the current command's arguments
        while (cmd[cmd_index] != NULL && strcmp(cmd[cmd_index], "|") != 0)
        {
            args[arg_index++] = cmd[cmd_index++];
        }
        args[arg_index] = NULL;

        if (cmd[cmd_index] != NULL)
        {
            cmd_index++; // Skip the "|"
        }

        pids[current_cmd] = fork();
        if (pids[current_cmd] == -1)
        {
            perror("fork");
            return 1;
        }

        if (pids[current_cmd] == 0)
        {
            // Child process: Set up pipes
            if (current_cmd > 0)
            {
                if (dup2(pipes[current_cmd - 1][0], STDIN_FILENO) == -1)
                {
                    perror("dup2");
                    exit(1);
                }
            }
            if (current_cmd < cmd_count - 1)
            {
                if (dup2(pipes[current_cmd][1], STDOUT_FILENO) == -1)
                {
                    perror("dup2");
                    exit(1);
                }
            }

            // Close all pipes
            for (int i = 0; i < cmd_count - 1; i++)
            {
                close(pipes[i][0]);
                close(pipes[i][1]);
            }

            // Execute the command using execute_command
            int result = execute_command(args, arg_index);
            exit(result); // Exit with the result of the command
        }

        // Parent: Close unused pipe ends
        if (current_cmd > 0)
        {
            close(pipes[current_cmd - 1][0]);
        }
        if (current_cmd < cmd_count - 1)
        {
            close(pipes[current_cmd][1]);
        }

        current_cmd++;
    }

    // Parent: Wait for all children
    int status;
    int last_status = 0;
    for (int i = 0; i < cmd_count; i++)
    {
        waitpid(pids[i], &status, 0);
        if (i == cmd_count - 1)
        {
            last_status = WEXITSTATUS(status);
        }
    }

    return last_status;
}
