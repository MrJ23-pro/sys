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
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include "redirection.h"

int apply_redirection(Redirection *redir) {
    // Redirection de l'entrée standard (<)
    if (redir->input_file != NULL) {
        int fd_in = open(redir->input_file, O_RDONLY);
        if (fd_in < 0) {
            perror("Erreur lors de l'ouverture du fichier pour la redirection d'entrée");
            return -1;
        }
        if (dup2(fd_in, STDIN_FILENO) < 0) {
            perror("Erreur lors de la redirection de l'entrée");
            close(fd_in);
            return -1;
        }
        close(fd_in);
    }

    // Redirection de la sortie standard (>, >>)
    if (redir->output_file != NULL) {
        printf("Redirection de sortie vers : %s\n", redir->output_file);

        int fd_out;
        if (redir->append_output) {
            fd_out = open(redir->output_file, O_WRONLY | O_CREAT | O_APPEND, 0644);
        } else if (redir->overwrite_output) {
            fd_out = open(redir->output_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        }

        if (fd_out < 0) {
            perror("Erreur lors de l'ouverture du fichier pour la redirection de sortie");
            return -1;
        }
        if (dup2(fd_out, STDOUT_FILENO) < 0) {
            perror("Erreur lors de la redirection de la sortie");
            close(fd_out);
            return -1;
        }
        close(fd_out);
    }

    // Redirection de la sortie d'erreur (2>, 2>>)
    if (redir->error_file != NULL) {
        int fd_err;
        if (redir->append_error) {
            fd_err = open(redir->error_file, O_WRONLY | O_CREAT | O_APPEND, 0644);
        } else if (redir->overwrite_error) {
            fd_err = open(redir->error_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        }

        if (fd_err < 0) {
            perror("Erreur lors de l'ouverture du fichier pour la redirection d'erreur");
            return -1;
        }
        if (dup2(fd_err, STDERR_FILENO) < 0) {
            perror("Erreur lors de la redirection de l'erreur");
            close(fd_err);
            return -1;
        }
        close(fd_err);
    }

    return 0; // Succès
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
        if (apply_redirection(&redir) != 0) {
        printf("Erreur lors de l'application des redirections.\n");
        free(arguments);
        free(commande);
        continue;
    }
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
