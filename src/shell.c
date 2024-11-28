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
#include "shell.h"
#include "external_command.h"
#include "internal_command.h"
#include "iterative_command.h"


#define ANSI_GREEN "\001\033[32m\002"
#define ANSI_RED "\001\033[91m\002"
#define ANSI_BLUE "\001\033[34m\002"
#define ANSI_CYAN "\001\033[36m\002"
#define ANSI_RESET "\001\033[00m\002"

typedef enum {
    CD,
    PWD,
    FTYPE,
    FOR,
    EXTERNE,
    EXIT
    
} AllCommands;


AllCommands get_command_type(const char *command) {
    if (strcmp(command, "cd") == 0) {
        return CD;
    } else if (strcmp(command, "pwd") == 0) {
        return PWD;
    } else if (strcmp(command, "ftype") == 0) {
        return FTYPE;
    }else if (strcmp(command, "for") == 0) {
        return FOR;
    } else if (strcmp(command, "exit") == 0) {
        return EXIT;
    } else {
        return EXTERNE;
    }

}
static int result =0;

int execute_command(char **arguments, size_t taille) {
    if (taille == 0 || arguments[0] == NULL) {
        printf("Erreur : aucune commande spécifiée.\n");
        return 1;
    }

    
    AllCommands cmd_type = get_command_type(arguments[0]);

    switch (cmd_type) {
        case CD:
            result = mon_cd(arguments);
            break;
        case PWD:
            result = mon_pwd();
            break;
        case FTYPE:
            result = ftype(arguments,taille);
            break;
        case FOR:
            result = my_for(arguments, taille);
            break;
        case EXIT:
            exit_shell(result, arguments);  
            break;
        case EXTERNE:
        default:
            result = commande_externe(arguments);  
            break;
    }

    return result;
}





void tronquer_repertoire(const char *cwd, char *output, size_t max_len)
{
    size_t len = strlen(cwd);

    if (len <= max_len)
    {
        snprintf(output, max_len + 1, "%s", cwd);
    }
    else
    {
        snprintf(output, max_len + 1, "...%s", cwd + (len - max_len + 3));
    }
}

void construire_prompt(char *prompt, size_t taille, int last_status, const char *cwd)
{
    char truncated_cwd[31];
    const char *status_color = last_status == 0 ? ANSI_GREEN : ANSI_RED;
    const char *dir_color = ANSI_BLUE;

    char status[10];
    if (last_status == 6.)
    { 
        snprintf(status, sizeof(status), "SIG");
    }
    else
    {
        snprintf(status, sizeof(status), "%d", last_status);
    }
    int visible_path_limit = 30 - (int)(strlen(status) + 4);

   
    tronquer_repertoire(cwd, truncated_cwd, visible_path_limit); // Limiter le répertoire à 30 - taille fixe restante

   
    snprintf(prompt, taille, "%s[%s]%s%s%s$ ",
             status_color, status,
             dir_color, truncated_cwd,
             ANSI_RESET);
}

char **parse_command(char *command, size_t *taille)
{

    int buffer_size = BUFFER_SIZE;
    int index = 0;
    char **tokens = malloc(buffer_size * sizeof(char *));
    char *token;

    if (!tokens)
    {
        printf("Erreur d'allocation initiale\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(command, " ");
    while (token != NULL)
    {
        tokens[index++] = token;

       
        if (index >= buffer_size)
        {
            buffer_size *= 2;
            char **temp = realloc(tokens, buffer_size * sizeof(char *));
            if (!temp)
            {
                free(tokens);
                printf("Erreur de réallocation\n");
                exit(EXIT_FAILURE);
            }
            tokens = temp;
        }

        token = strtok(NULL, " ");
    }

    tokens[index] = NULL;
    *taille = index;

    return tokens;
}