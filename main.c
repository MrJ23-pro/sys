#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <readline/readline.h>
#include <readline/history.h>

#include "external_command.h"
#include "iterative_command.h"
#include "internal_command.h"
#include "shell.h"


int main()
{
    char prompt[1080]; 
    char cwd[1024];
    char *commande;
    int result = 0;
    size_t taille = 0;


    while (1)
    {
        if (getcwd(cwd, sizeof(cwd)) == NULL)
        {
            perror("getcwd() error");
            break;
        }

        
        construire_prompt(prompt, sizeof(prompt), result, cwd);

        rl_outstream = stderr;
        commande = readline(prompt);

        if (commande == NULL)
        {
  
            exit_shell(result,NULL);
        }

        if (*commande != '\0') 
        {
            add_history(commande);
        }
        if (*commande == '\0')
        { 
            free(commande);
            continue;
        }

        char **argumentstest = parse_command(commande, &taille);
        char *token = strtok(commande, " ");

        char *arguments = strtok(NULL, "");

        if (strcmp(argumentstest[0], "pwd") == 0)
        {
            result = mon_pwd();
        }
        else if (strcmp(argumentstest[0], "cd") == 0)
        {
            result = mon_cd(argumentstest);
        }
        else if (strcmp(argumentstest[0], "exit") == 0)
        {
            
            exit_shell(result,argumentstest);

        }
        else if (strcmp(argumentstest[0], "ftype") == 0)
        {

            result = ftype(argumentstest,taille);
        }
        else if (strcmp(argumentstest[0], "for") == 0)
        {
            result = my_for(argumentstest, taille);
        }
        else
        {
            result = commande_externe(argumentstest);
        }

        free(argumentstest);

        free(commande);
    }

    return 0;
}