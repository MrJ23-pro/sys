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
#include "commande_struct.h"
#include "ifcommande.h"


extern int val_retour_redirection; // Variable pour stocker le resultat de la redirection

int main()
{
    char prompt[1080]; // Initialise le prompt
    char cwd[1024];    // Initialise le cwd
    char *commande;    // Initialise la commande
    int result = 0;     // Initialise le résultat
    size_t taille = 0;  // Initialise la taille

    // Boucle infinie pour le prompt
    while (1)
    {
        if (getcwd(cwd, sizeof(cwd)) == NULL) // Récupere chemin du dossier courant et on le met dans cwd -> si erreur on break
        {
            perror("getcwd() error");
            break;
        }

        construire_prompt(prompt, sizeof(prompt), result, cwd); // Construit le prompt

        rl_outstream = stderr;       // On redirige les erreurs vers stderr
        commande = readline(prompt); // On lit la commande

        if (commande == NULL) // Si commande est vide(Ctrl D) on sort du shell
        {

            exit_shell(result, NULL, 0);
        }

        if (*commande != '\0') // Si commande n'est pas vide on l'ajoute à l'historique
        {
            add_history(commande); // Ajoute la commande à l'historique
        }
        if (*commande == '\0') // Si commande est vide on continue
        {
            free(commande); // On libère la mémoire
            continue;
        }
        int old_in = dup(0);
        int old_out = dup(1); // On duplique la sortie standard
        int old_err = dup(2); // On duplique la sortie d'erreur
                              // printf("0-je rentre dans while\n");
        val_retour_redirection = 0;
        char **argumentstest = parse_command(commande, &taille); // On parse la commande

        
             IfCommand if_cmd;
    // On vérifie si la commande est une instruction if 
            if (parse_if_command(argumentstest, taille, &if_cmd)) {
            
             result = execute_if_command(&if_cmd);
             free_if_command(&if_cmd);
        } else 

        // On vérifie si la commande contient un point virgule ou non
         if (contains_pointVirgule(argumentstest, taille) == 2)
        {
            result = execute_sequence(argumentstest);
        }

        // On vérifie si la commande contient un pipe ou non
        else if (contains_pipe(argumentstest, taille)==2)
        {

            result = execute_pipelines(argumentstest);
        }
        else
        {
            // On vérifie si la commande contient une redirection ou non
            if (val_retour_redirection != 1)
            {
                result = execute_command(argumentstest, taille);
            }
            else
            {
                result = 1;
            }
        }
        free(argumentstest); // On libère la mémoire
        dup2(old_in, 0);
        dup2(old_out, 1); // On redirige la sortie standard
        dup2(old_err, 2); // On redirige la sortie d'erreur

        close(old_out); // On ferme la sortie standard
        close(old_err); // On ferme la sortie d'erreur

        free(commande); // On libère la mémoire
    }

    return 0;
}