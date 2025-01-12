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
#include "redirection.h"
#include "pipelines.h"
#include "ifcommande.h"
#include "commande_struct.h"
// Variable pour stocker le resultat de la redirection
int val_retour_redirection = 0;

// Fonction pour recuperer le type de la commande
AllCommands get_command_type(const char *command)
{
    if (strcmp(command, "cd") == 0) // Si la commande est cd
    {
        return CD;
    }
    else if (strcmp(command, "pwd") == 0) // Si la commande est pwd
    {
        return PWD;
    }
    else if (strcmp(command, "ftype") == 0) // Si la commande est ftype
    {
        return FTYPE;
    }
    else if (strcmp(command, "for") == 0) // Si la commande est for
    {
        return FOR;
    }
    else if (strcmp(command, "exit") == 0) // Si la commande est exit
    {
        return EXIT;
    }
    else if (strcmp(command, "if") == 0)
    {
        return IF;
    }
    else // Sinon la commande est externe
    {
        return EXTERNE;
    }
}
// Variable pour stocker le resultat de la commande
static int result = 0; // Variable pour stocker le resultat de la commande

// Fonction pour executer la commande
// Fonction pour exécuter une commande avec ses arguments
int execute_command(char **arguments, size_t taille)
{

    // Vérifie si aucune commande n'a été spécifiée
    if (taille == 0 || arguments[0] == NULL)
    {
        perror("Erreur : aucune commande spécifiée.");
        return 1;
    }

    // for (size_t i = 0; i < taille; i++)
    // {
    //     if (arguments[i] != NULL)
    //     {
    //         printf("arguments[%zu] = '%s'\n", i, arguments[i]);
    //     }
    //     else
    //     {
    //         printf("arguments[%zu] = NULL\n", i);
    //     }
    // }
    int r = contains_redirection(arguments, &taille);
    if (r == 3)
    {
        //  printf("ddd\n");
        if (contains_pointVirgule(arguments, taille) && ((strcmp(arguments[0], "for")) != 0 || check_semicolon_after_for(arguments) != 1) && (strcmp(arguments[0], "if")) != 0)
        {
            result = execute_sequence(arguments);
        }
        else
        {
            result = my_for(arguments, taille);
        }
    }
    else if (r == 4)
    {
        if (contains_pipe(arguments, taille) && (strcmp(arguments[0], "for")) != 0 && (strcmp(arguments[0], "if")) != 0)
        {
            result = execute_pipelines(arguments);
        }
    }
    else if (r != 0)
    {
        // printf("rrrrr\n");
        result = r;
    }
    else
    {
        // for (size_t i = 0; i < taille; i++)
        // {
        //     if (arguments[i] != NULL)
        //     {
        //         printf("argumentsapres[%zu] = '%s'\n", i, arguments[i]);
        //     }
        //     else
        //     {
        //         printf("argumentsapres[%zu] = NULL\n", i);
        //     }
        // }

        // Si la commande contient un point-virgule, exécute une séquence de commandes
        if (contains_pointVirgule(arguments, taille) && (strcmp(arguments[0], "for")) != 0 && (strcmp(arguments[0], "if")) != 0)
        {
            result = execute_sequence(arguments);
        }
        // Si la commande contient un pipe, exécute les pipelines
        else if (contains_pipe(arguments, taille) && (strcmp(arguments[0], "for")) != 0 && (strcmp(arguments[0], "if")) != 0)
        {
            result = execute_pipelines(arguments);
        }
        else
        {
            // Récupère le type de la commande
            AllCommands cmd_type = get_command_type(arguments[0]);

            // Exécute la commande en fonction de son type
            switch (cmd_type)
            {
            case CD:
                result = mon_cd(arguments, taille);
                break;
            case PWD:
                result = mon_pwd(taille);
                break;
            case FTYPE:
                result = ftype(arguments, taille);
                break;
            case FOR:
                result = my_for(arguments, taille);
                break;
            case EXIT:
                result = exit_shell(result, arguments, taille);
                break;
            case IF:
                IfCommand if_cmd;

                // Analyse et exécute la commande conditionnelle "if"
                if (parse_if_command(arguments, taille, &if_cmd))
                {
                    result = execute_if_command(&if_cmd);
                    free_if_command(&if_cmd);
                }
                break;
            case EXTERNE:
            default:
                // Exécute une commande externe
                result = commande_externe(arguments);
                break;
            }
        }
    }

    // Retourne le résultat de la commande
    return result;
}
// Fonction pour tronquer un repertoire
void tronquer_repertoire(const char *cwd, char *output, size_t max_len)
{
    size_t len = strlen(cwd); // Taille du repertoire

    if (len <= max_len) // Si la taille du repertoire est inferieur à max_len
    {
        snprintf(output, max_len + 1, "%s", cwd); // On copie le repertoire dans output
    }
    else
    {
        snprintf(output, max_len + 1, "...%s", cwd + (len - max_len + 3)); // Sinon on copie les 3 derniers caracteres du repertoire
    }
}

// Fonction pour construire  le prompt
void construire_prompt(char *prompt, size_t taille, int last_status, const char *cwd)
{
    char truncated_cwd[31];                                              // Initilisation du repertoire tronqué
    const char *status_color = last_status == 0 ? ANSI_GREEN : ANSI_RED; // Couleur du status
    const char *dir_color = ANSI_BLUE;                                   // Couleur du repertoire
    extern volatile sig_atomic_t command_interrupted;
    extern volatile sig_atomic_t sigint_structured;

    char status[10];

    if (command_interrupted || sigint_structured)
    {
        snprintf(status, sizeof(status), "SIG");
        command_interrupted = 0;
    }
    else
    {
        snprintf(status, sizeof(status), "%d", last_status);
    }

    int limite_visible = 30 - (int)(strlen(status) + 4); // Limite du repertoire visible

    tronquer_repertoire(cwd, truncated_cwd, limite_visible); // Limiter le répertoire à 30 - taille fixe restante

    snprintf(prompt, taille, "%s[%s]%s%s%s$ ",
             status_color, status,
             dir_color, truncated_cwd,
             ANSI_RESET); // Construction du prompt
}

/*
    -> Fonction pour parser la commande
    -> On découpe la commande en tokens
    -> On vérifie si c'est une redirection || un pipe
    -> On effectue les redirections
    -> On retourne le tableau de tokens

*/
char **parse_command(char *command, size_t *taille)
{
    // Initialisation des variables
    int buffer_size = BUFFER_SIZE;
    int index = 0;
    char *token;
    char **tokens = malloc(buffer_size * sizeof(char *));

    if (!tokens)
    {
        printf("Erreur d'allocation initiale\n");
        exit_shell(EXIT_FAILURE, NULL, 0);
    }
    // On découpe la commande en tokens
    token = strtok(command, " ");
    while (token != NULL)
    { // Tant que le token n'est pas NULL

        if (strcmp(token, "|") == 0)
        {                            // Si le token est un pipe
            tokens[index++] = token; // On l'ajoute au tableau de tokens
        }
        // Si le token est une redirection
        // else if (strcmp(token, "<") == 0 || strcmp(token, ">") == 0 ||
        //          strcmp(token, ">>") == 0 || strcmp(token, "2>") == 0 ||
        //          strcmp(token, "2>>") == 0 || strcmp(token, ">|") == 0 || strcmp(token, "2>|") == 0)
        // {
        //     // Si la commande précédente est exit
        //     if (index > 0 && strcmp(tokens[index - 1], "exit") == 0)
        //     {

        //         free(tokens);
        //         exit_shell(EXIT_SUCCESS, NULL, 0); // Quitte immédiatement
        //     }

        //     char *symb = token;        // On stocke le symbole de redirection
        //     token = strtok(NULL, " "); // On récupère le token suivant
        //     if (token == NULL)
        //     {
        //         printf("Erreur de syntaxe\n");
        //         free(tokens);                      // On libère la mémoire
        //         exit_shell(EXIT_FAILURE, NULL, 0); // On sort du shell
        //     }
        //     else if (token != NULL)
        //     {                                                          // Si le token n'est pas NULL
        //         val_retour_redirection = all_redirection(symb, token); // On effectue la redirection
        //     }
        // }
        else
        {
            tokens[index++] = token; // On ajoute le token au tableau de tokens
        }

        if (index >= buffer_size)
        {                                                                // Si l'index est supérieur à la taille du buffer
            buffer_size *= 2;                                            // On double la taille du buffer
            char **temp = realloc(tokens, buffer_size * sizeof(char *)); // On réaloue la mémoire
            if (!temp)
            {                 // Si la réallocation a échoué
                free(tokens); // On libère la mémoire
                printf("Erreur de réallocation\n");
                exit_shell(EXIT_FAILURE, NULL, 0); // On sort du shell
            }
            tokens = temp; // On met à jour le tableau de tokens
        }

        token = strtok(NULL, " "); // On récupère le token suivant
    }

    tokens[index] = NULL; // On termine le tableau de tokens par NULL
    *taille = index;      // On met à jour la taille du tableau de tokens
    return tokens;        // On retourne le tableau de tokens
}

// Fonction pour vérifier si la commande contient un pipe
int contains_pipe(char **args, size_t taille)
{
    for (size_t i = 0; i < taille; i++) // On parcourt les arguments
    {
        if (strcmp(args[i], "|") == 0) // Si on trouve un pipe on retourne 1
        {
            return 1;
        }
    }
    return 0;
}

int contains_pointVirgule(char **args, size_t taille)
{
    for (size_t i = 0; i < taille; i++) // On parcourt les arguments
    {
        if (strcmp(args[i], ";") == 0) // Si on trouve un point virgule on retourne 1
        {
            return 1;
        }
    }
    return 0;
}
int contains_redirection(char **arg, size_t *taille)
{
    // Si le premier argument est "for", retourne immédiatement une valeur spécifique
    if (strcmp(arg[0], "for") == 0)
    {
        return 3;
    }

    if (contains_pipe(arg, *taille))
    {
        return 4;
    }

    size_t i = 0; // Indice pour parcourir les arguments

    // Parcourt les arguments tant qu'il y en a
    while (i < *taille)
    {
        // Vérifie si l'argument courant est une redirection
        if (strcmp(arg[i], "<") == 0 || strcmp(arg[i], ">") == 0 ||
            strcmp(arg[i], ">>") == 0 || strcmp(arg[i], "2>") == 0 ||
            strcmp(arg[i], "2>>") == 0 || strcmp(arg[i], ">|") == 0 || strcmp(arg[i], "2>|") == 0)
        {
            // Si la commande précédente est "exit"
            if (i > 0 && strcmp(arg[i - 1], "exit") == 0)
            {
                free(arg);                         // Libère la mémoire des arguments
                exit_shell(EXIT_SUCCESS, NULL, 0); // Quitte immédiatement
            }

            // Récupère le symbole de redirection
            char *symb = arg[i];

            // Vérifie qu'il y a un fichier après le symbole
            if (i + 1 >= *taille || arg[i + 1] == NULL)
            {
                printf("Erreur de syntaxe : redirection sans fichier.\n");
                exit_shell(EXIT_FAILURE, NULL, 0); // Quitte en erreur
            }

            // Récupère le fichier cible
            char *file = arg[i + 1];

            // Effectue la redirection
            val_retour_redirection = all_redirection(symb, file);

            // Décale les éléments du tableau pour supprimer le symbole et le fichier
            for (size_t j = i; j < *taille - 2; j++) // On déplace les éléments vers la gauche
            {
                arg[j] = arg[j + 2]; // On saute les deux éléments à supprimer
            }

            // Met les derniers éléments à NULL pour éviter des références indésirables
            arg[*taille - 1] = NULL;
            arg[*taille - 2] = NULL;

            // Mise à jour de la taille du tableau
            *taille -= 2;

            // On reste au même indice pour vérifier l'élément suivant après le déplacement
        }
        else
        {
            // Passe à l'argument suivant si ce n'est pas une redirection
            i++;
        }
    }

    // Retourne le statut final des redirections
    return val_retour_redirection;
}
