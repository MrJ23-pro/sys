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
#include <fcntl.h> // pour flags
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
// Fonction qui applique les redirections
void apply_redirection(Redirection *redir) {
    int fd;

    // Redirection d'entrée standard (stdin)
    if (redir->input_file) {
        fd = open(redir->input_file, O_RDONLY);  // Ouvrir fichier en mode lecture
        if (fd < 0) {
            perror("Erreur ouverture entrée");
            exit(EXIT_FAILURE);  // Si ouverture échoue erreur
        }
        dup2(fd, STDIN_FILENO);  // Remplacer stdin par fichier
        close(fd); 
    }

    // Redirection de la sortie standard (stdout)
    if (redir->output_file) {
        int flags = O_WRONLY | O_CREAT | (redir->append_output ? O_APPEND : O_TRUNC);
        if (redir->overwrite_output) {
            flags |= O_TRUNC;  // Force écrasement si >|  utilisé
        }
        fd = open(redir->output_file, flags, 0644);  // Ouvrir/créer le fichier en mode écriture
        if (fd < 0) {
            perror("Erreur ouverture sortie");
            exit(EXIT_FAILURE);  // Si ouverture échoue erreur
        }
        dup2(fd, STDOUT_FILENO);  // Remplacer stdout par fichier
        close(fd); 
    }

    // Redirection de la sortie d'erreur (stderr)
    if (redir->error_file) {
        int flags = O_WRONLY | O_CREAT | (redir->append_error ? O_APPEND : O_TRUNC);
        fd = open(redir->error_file, flags, 0644);  // Ouvrir/créer le fichier d'erreur
        if (fd < 0) {
            perror("Erreur ouverture erreur");
            exit(EXIT_FAILURE);  // Si ouverture échoue erreur
        }
        dup2(fd, STDERR_FILENO);  // Remplacer stderr par fichier d'erreur
        close(fd); 
    }
}



int execute_command(char **arguments, size_t taille) 
{
    if (taille == 0 || arguments[0] == NULL) // Si il n'y a pas de commande, on retourne une erreur
    {
        printf("Erreur : aucune commande spécifiée.\n");
        return 1;
    }

    AllCommands cmd_type = get_command_type(arguments[0]); // On récupère le type de la commande

    Redirection redir;  // Structure pour les redirections
    redir.input_file = NULL;
    redir.output_file = NULL;
    redir.error_file = NULL;
    redir.append_output = 0;
    redir.append_error = 0;
    redir.overwrite_output = 0;
    redir.overwrite_error = 0;

    // Analyse des arguments et des redirections
    char **clean_arguments = parse_command(arguments[0], &taille, &redir);

    // Appliquer les redirections si elles sont présentes
    if (redir.input_file || redir.output_file || redir.error_file) {
        apply_redirection(&redir);  
    }

    // Variable pour stocker le résultat de la commande
    int result = 0;

    // Switch pour exécuter la bonne commande
    switch (cmd_type)
    {
    case CD:
        result = mon_cd(clean_arguments, taille);
        break;
    case PWD:
        result = mon_pwd();
        break;
    case FTYPE:
        result = ftype(clean_arguments, taille);
        break;
    case FOR:
        result = my_for(clean_arguments, taille);
        break;
    case EXIT:
        exit_shell(result, clean_arguments);
        break;
    case EXTERNE:
    default:
        result = commande_externe(clean_arguments);
        break;
    }

    return result; // Retourner le résultat de la commande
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

char **parse_command(char *command, size_t *taille, Redirection *redir) {
    int buffer_size = BUFFER_SIZE; // Taille initiale du tableau de tokens
    int index = 0; // Position actuelle dans le tableau de tokens
    char **tokens = malloc(buffer_size * sizeof(char *));
    char *token;

    if (!tokens) {
        printf("Erreur d'allocation initiale\n");
        return NULL;
    }

    // Initialiser la structure Redirection
    redir->input_file = NULL;
    redir->output_file = NULL;
    redir->error_file = NULL;
    redir->append_output = 0;
    redir->append_error = 0;

    token = strtok(command, " ");
    while (token != NULL) {
        // Gérer les redirections
        if (strcmp(token, "<") == 0) {
            // Redirection d'entrée
            token = strtok(NULL, " ");
            if (token != NULL) {
                redir->input_file = strdup(token);
            } else {
                printf("Erreur : Aucun fichier spécifié après '<'.\n");
                free(tokens);
                return NULL;
            }
        } else if (strcmp(token, ">") == 0) {
            // Redirection de sortie avec écrasement
            token = strtok(NULL, " ");
            if (token != NULL) {
                redir->output_file = strdup(token);
                redir->overwrite_output = 1;
            } else {
                printf("Erreur : Aucun fichier spécifié après '>'.\n");
                free(tokens);
                return NULL;
            }
        } else if (strcmp(token, ">>") == 0) {
            // Redirection de sortie en ajout
            token = strtok(NULL, " ");
            if (token != NULL) {
                redir->output_file = strdup(token);
                redir->append_output = 1;
            } else {
                printf("Erreur : Aucun fichier spécifié après '>>'.\n");
                free(tokens);
                return NULL;
            }
        } else if (strcmp(token, "2>") == 0) {
            // Redirection de la sortie erreur avec écrasement
            token = strtok(NULL, " ");
            if (token != NULL) {
                redir->error_file = strdup(token);
                redir->overwrite_error = 1;
            } else {
                printf("Erreur : Aucun fichier spécifié après '2>'.\n");
                free(tokens);
                return NULL;
            }
        } else if (strcmp(token, "2>>") == 0) {
            // Redirection de la sortie erreur en ajout
            token = strtok(NULL, " ");
            if (token != NULL) {
                redir->error_file = strdup(token);
                redir->append_error = 1;
            } else {
                printf("Erreur : Aucun fichier spécifié après '2>>'.\n");
                free(tokens);
                return NULL;
            }
        } else {
            // Commande normale ou argument
            tokens[index++] = strdup(token);
            if (index >= buffer_size) {
                buffer_size *= 2;
                char **temp = realloc(tokens, buffer_size * sizeof(char *));
                if (!temp) {
                    printf("Erreur de réallocation\n");
                    free(tokens);
                    return NULL;
                }
                tokens = temp;
            }
        }

        token = strtok(NULL, " ");
    }

    tokens[index] = NULL; // Terminer la liste des arguments par NULL
    *taille = index; // Mettre à jour la taille des arguments
    return tokens;
}
