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
       result = execute_command(argumentstest, taille);
        free(argumentstest);

        free(commande);
    }

    return 0;
}