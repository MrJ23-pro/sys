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
#include "redirection.h"
#include "pipelines.h"




int main() {
    char prompt[1080]; 
    char cwd[1024];    
    char *commande;    
    int result = 0;
    size_t taille = 0;

    while (1) {
        if (getcwd(cwd, sizeof(cwd)) == NULL) {
            perror("getcwd() error");
            break;
        }

        construire_prompt(prompt, sizeof(prompt), result, cwd); 

        rl_outstream = stderr;       
        commande = readline(prompt); 

        if (commande == NULL) {
            exit_shell(result, NULL);
        }

        if (*commande != '\0') {
            add_history(commande);
        }
        if (*commande == '\0') {
            free(commande);
            continue;
        }

        int old_out = dup(1);
        int old_err = dup(2);

        char **argumentstest = parse_command(commande, &taille);

        // Vérification si la commande est une boucle "for"
        if (strcmp(argumentstest[0], "for") == 0) {
            result = my_for(argumentstest, taille); // Appel de la fonction my_for pour traiter la commande "for"
        } else if (contains_pipe(argumentstest, taille)) {
            result = execute_pipelines(argumentstest); // Exécution des pipelines
        } else {
            result = execute_command(argumentstest, taille); // Exécution des autres commandes
        }

        free(argumentstest);

        dup2(old_out, 1); 
        dup2(old_err, 2); 

        close(old_out); 
        close(old_err); 

        free(commande);
    }

    return 0;
}
