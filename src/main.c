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

int main()
{
    char prompt[1080]; // Initialise le prompt
    char cwd[1024];    // Initialise le cwd
    char *commande;    // Initialise la commande
    int result = 0;
    size_t taille = 0;

    while (1)
    {
        // Récupère le chemin du répertoire courant
        if (getcwd(cwd, sizeof(cwd)) == NULL)
        {
            perror("getcwd() error");
            break;
        }

        // Construit le prompt
        construire_prompt(prompt, sizeof(prompt), result, cwd);

        rl_outstream = stderr; // Redirige les erreurs vers stderr
        commande = readline(prompt); // Lit la commande

        if (commande == NULL) // Si commande est vide (Ctrl+D)
        {
            exit_shell(result, NULL);
        }

        if (*commande != '\0')
        {
            add_history(commande); // Ajoute la commande à l'historique
        }

        // Initialise la structure Redirection
        Redirection redir = {0};

        // Parse la commande pour séparer les arguments et redirections
        char **arguments = parse_command(commande, &taille, &redir);
        if (arguments == NULL)
        {
            printf("Erreur dans le parsing de la commande.\n");
            free(commande);
            continue;
        }

        // Applique les redirections si nécessaires
        if (redir.input_file || redir.output_file || redir.error_file)
        {
            if (apply_redirection(&redir) != 0)
            {
                printf("Erreur lors de l'application des redirections.\n");
                free(arguments);
                free(commande);
                continue;
            }
        }

        // Exécute la commande
        result = execute_command(arguments, taille);

        // Libération de la mémoire
        for (size_t i = 0; i < taille; i++)
        {
            free(arguments[i]);
        }
        free(arguments);
        free(commande);

        // Libère les noms de fichiers de redirection
        if (redir.input_file)
            free(redir.input_file);
        if (redir.output_file)
            free(redir.output_file);
        if (redir.error_file)
            free(redir.error_file);
    }

    return 0;
}
