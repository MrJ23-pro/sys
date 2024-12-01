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
    char prompt[1080]; //Initialise le prompt
    char cwd[1024]; //Initialise le cwd
    char *commande; //Initialise la commande
    int result = 0;
    size_t taille = 0;

    Redirection redir;

//Boucle infinie pour le prompt
    while (1)
    {
        if (getcwd(cwd, sizeof(cwd)) == NULL)  //Récupere chemin du dossier courant et on le met dans cwd -> si erreur on break
        {
            perror("getcwd() error");
            break;
        }

        construire_prompt(prompt, sizeof(prompt), result, cwd); //Construit le prompt

        rl_outstream = stderr; //On redirige les erreurs vers stderr
        commande = readline(prompt); //On lit la commande

        if (commande == NULL) //Si commande est vide(Ctrl D) on sort du shell
        {

            exit_shell(result, NULL); 
        }

        if (*commande != '\0') //Si commande n'est pas vide on l'ajoute à l'historique
        {
            add_history(commande); //Ajoute la commande à l'historique
        }
        if (*commande == '\0')  //Si commande est vide on continue
        {
            free(commande); //On libère la mémoire
            continue;
        }

        char **argumentstest = parse_command(commande, &taille,&redir); //On parse la commande
        result = execute_command(argumentstest, taille); //On execute la commande
        free(argumentstest); //On libère la mémoire

        free(commande); //On libère la mémoire
    }

    return 0;
}