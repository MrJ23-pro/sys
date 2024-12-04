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
    else // Sinon la commande est externe
    {
        return EXTERNE;
    }
}
static int result = 0;  // Variable pour stocker le resultat de la commande

// Fonction pour executer la commande
int execute_command(char **arguments, size_t taille) 
{
    if (taille == 0 || arguments[0] == NULL) //Si il n'y a pas de commande->Erreur
    {
        printf("Erreur : aucune commande spécifiée.\n");
        return 1;
    }

    AllCommands cmd_type = get_command_type(arguments[0]); // Sinon ecuperer le type de la commande

    //Switch pour executer la bonne commande 
    switch (cmd_type)
    {
    case CD:
        result = mon_cd(arguments,taille);
        break;
    case PWD:
        result = mon_pwd();
        break;
    case FTYPE:
        result = ftype(arguments, taille);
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

    return result; // Retourner le resultat de la commande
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
    char truncated_cwd[31]; // Initilisation du repertoire tronqué
    const char *status_color = last_status == 0 ? ANSI_GREEN : ANSI_RED; // Couleur du status
    const char *dir_color = ANSI_BLUE; // Couleur du repertoire

    char status[10];
    if (last_status == 6.)
    {
        snprintf(status, sizeof(status), "SIG"); //On stocke le status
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

// Fonction pour parser une commande
char **parse_command(char *command, size_t *taille)
{

    int buffer_size = BUFFER_SIZE; // Taille du buffer
    int index = 0; 
    char *token; 
    char **tokens = malloc(buffer_size * sizeof(char *)); // Allocation de la memoire pour les tokens
    if (!tokens) // Si l'allocation a échoué
    {
        printf("Erreur d'allocation initiale\n");
        exit_shell(EXIT_FAILURE,NULL);
    }

    token = strtok(command, " "); // On découpe la commande en tokens
    while (token != NULL) // Tant qu'il y a des tokens
    {
        
         if (strcmp(token, "<") == 0 || strcmp(token, ">") == 0 || strcmp(token, ">>") == 0 || strcmp(token, "2>") == 0 || strcmp(token, "2>>") == 0) {
            char *symb = token;
            token = strtok(NULL, " ");
            if (token != NULL) {
         
                if (all_redirection(symb, token) ==-1) {
                    free(tokens);
                    exit_shell(EXIT_FAILURE,NULL);
                }
            } else {
                printf("Erreur: fichier de redirection manquant pour l'opérateur %s\n", symb);
                free(tokens);
                exit_shell(EXIT_FAILURE,NULL);
            }
        } else {
            tokens[index++] = token; // On les stocke dans le tableau de tokens
        }

        if (index >= buffer_size) // Si on a atteint la taille du buffer
        {
            buffer_size *= 2; // On double la taille du buffer
            char **temp = realloc(tokens, buffer_size * sizeof(char *)); // On réaloue la mémoire
            if (!temp) // Si la réallocation a échoué
            {
                free(tokens); // On libère la mémoire
                printf("Erreur de réallocation\n"); // On affiche un message d'erreur
                exit_shell(EXIT_FAILURE,NULL); // On quitte le programme
            }
            tokens = temp; // On met à jour le tableau de tokens
        }

        token = strtok(NULL, " "); // On passe au token suivant
    }

    tokens[index] = NULL; // On met NULL à la fin du tableau de tokens
    *taille = index; // On met à jour la taille du tableau de tokens

    return tokens; // On retourne le tableau de tokens
}