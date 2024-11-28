#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <dirent.h>
#include <string.h>
#include <limits.h> //pour PATH_MAX
#include <errno.h>
#include <libgen.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "internal_command.h"

int mon_pwd()
{
    char path[PATH_MAX];

    if (getcwd(path, sizeof(path)) == NULL)
    {
        perror("getcwd");
        return 1;
    }

    if (write(1, path, strlen(path)) < 0)
    {
        perror("write");
        return 1;
    }

    if (write(1, "\n", 1) < 0)
    {
        perror("write");
        return 1;
    }

    return 0;
}
void exit_shell(int result, char **arguments)
{
    int exit_value = result;

    if (arguments != NULL && arguments[1] != NULL)
    {
        char *endptr;
        long value = strtol(arguments[1], &endptr, 10);
        if (*endptr == '\0')
        {
            exit_value = (int)value;
        }
        else
        {
            printf("Argument invalide pour 'exit': %s\n", arguments[1]);
        }
    }

    if (arguments != NULL)
    {
        free(arguments);
    }

    clear_history();
    exit(exit_value);
}

int ftype(char **ref, size_t taille)
{
    if (taille > 2)
    {
        printf("Trop d'arguments\n");
        return 1;
    }
    if (ref[1] == NULL)
    {
        printf("Pas d'arguments\n");
        return 1;
    }
    struct stat st;
    if (lstat(ref[1], &st) != 0)
    {
        perror("ftype");
        return 1;
    }

    if (S_ISREG(st.st_mode))
    {
        if (write(STDOUT_FILENO, "regular file\n", 13) < 0)
        {
            return 1;
        }
    }
    else if (S_ISDIR(st.st_mode))
    {
        if (write(STDOUT_FILENO, "directory\n", 10) < 0)
        {
            return 1;
        }
    }
    else if (S_ISLNK(st.st_mode))
    {
        if (write(STDOUT_FILENO, "symbolic link\n", 14) < 0)
        {
            return 1;
        }
    }
    else if (S_ISFIFO(st.st_mode))
    {
        if (write(STDOUT_FILENO, "named pipe\n", 11) < 0)
        {
            return 1;
        }
    }
    else
    {
        if (write(STDOUT_FILENO, "other\n", 6) < 0)
        {
            return 1;
        }
    }
    return 0;
}

int mon_cd(char **arguments)
{
    char cwd[PATH_MAX];

    if (getcwd(cwd, sizeof(cwd)) == NULL)
    {
        perror("getcwd");
        return 1;
    }

    if (arguments[1] == NULL)
    {
        char *home = getenv("HOME");
        if (home == NULL)
        {
            return 1;
        }

        setenv("OLDPWD", cwd, 1);

        if (chdir(home) < 0)
        {
            perror("chdir");
            return 1;
        }
        return 0;
    }

    if (strcmp(arguments[1], "-") == 0)
    {
        char *oldpwd = getenv("OLDPWD");
        if (oldpwd == NULL)
        {
            return 1;
        }

        if (chdir(oldpwd) < 0)
        {
            perror("chdir");
            return 1;
        }

        setenv("OLDPWD", cwd, 1);
        return 0;
    }

    struct stat st;
    if (stat(arguments[1], &st) != 0 || !S_ISDIR(st.st_mode))
    {
        perror("stat");
        return 1;
    }

    setenv("OLDPWD", cwd, 1);

    if (chdir(arguments[1]) < 0)
    {
        perror("chdir");
        return 1;
    }

    return 0;
}
