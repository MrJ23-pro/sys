#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <limits.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include "external_command.h"
#include "internal_command.h"
#include "shell.h"

// Vérifie si les arguments sont corrects pour la commande "for"
int verif_arguments(char **arguments, size_t taille) {
    if (taille < 8) {  // Vérifie qu'il y a assez d'arguments
        fprintf(stderr, "Erreur : nombre d'arguments insuffisant.\n");
        return 1;
    }

    // Vérifie la syntaxe de base : "for ... in { ... }"
    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[taille - 1], "}") != 0) {
        fprintf(stderr, "Erreur : syntaxe invalide.\n");
        return 1;
    }

    size_t index = 0;
    for (size_t i = 3; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) {
            index = i + 1;  // Position après '{'
            break;
        }
    }

    if (index == 0 || index >= taille - 1) {
        fprintf(stderr, "Erreur : '{' manquant ou mal placé.\n");
        return 1;
    }

    return index;
}

// Récupère les options de la commande "for"
char **recuperation_option(char **arguments, size_t taille, size_t *index, int indexArgument) {
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *));
    if (tableau == NULL) {
        perror("tableau NULL");
        return NULL;
    }
    tableau[0] = arguments[indexArgument];  // On récupère la commande après "in"
    size_t j = 1;
    int k = indexArgument + 1;
    for (size_t i = k; i < taille - 2; i++) {
        tableau[j++] = arguments[i];
    }
    *index = j;
    return tableau;
}

// Fonction pour exécuter la commande
int execute_command(char **arguments, size_t taille) {
    if (taille == 0 || arguments[0] == NULL) {
        printf("Erreur : aucune commande spécifiée.\n");
        return 1;
    }

    pid_t pid = fork();
    if (pid == 0) {
        execvp(arguments[0], arguments);
        exit(1);  // Si execvp échoue, on quitte avec un code d'erreur
    } else if (pid > 0) {
        waitpid(pid, NULL, 0);  // Attendre la fin du processus enfant
    } else {
        perror("Erreur lors de fork");
        return -1;
    }
    return 0;
}

// Fonction pour exécuter des commandes séparées par ;
int executer_commandes_structures(char **arguments, size_t taille) {
    size_t i = 0;
    char *command[taille];
    size_t j = 0;

    while (i < taille) {
        if (strcmp(arguments[i], ";") == 0) {
            command[j] = NULL;
            if (execute_command(command, j) == -1) return -1;
            j = 0;
        } else {
            command[j++] = arguments[i];
        }
        i++;
    }

    if (j > 0) {
        command[j] = NULL;
        if (execute_command(command, j) == -1) return -1;
    }

    return 0;
}

// Fonction pour exécuter une commande de type if (TEST { CMD })
int executer_if(char **arguments, size_t taille) {
    size_t index_test_end = 3;
    char **test_arguments = malloc(index_test_end * sizeof(char *));
    memcpy(test_arguments, arguments + 1, index_test_end * sizeof(char *));  

    int test_result = execute_command(test_arguments, index_test_end);
    if (test_result == 0) {
        char **cmd_arguments = arguments + index_test_end + 1;
        return execute_command(cmd_arguments, taille - index_test_end - 1);
    }

    return 0;
}

// Fonction pour exécuter une commande de type if (TEST { CMD1 } else { CMD2 })
int executer_if_else(char **arguments, size_t taille) {
    size_t index_test_end = 3;
    char **test_arguments = malloc(index_test_end * sizeof(char *));
    memcpy(test_arguments, arguments + 1, index_test_end * sizeof(char *));  

    int test_result = execute_command(test_arguments, index_test_end);
    size_t index_cmd1_start = index_test_end + 2;
    size_t index_cmd2_start = taille - 1;

    if (test_result == 0) {
        char **cmd1_arguments = arguments + index_cmd1_start;
        return execute_command(cmd1_arguments, taille - index_cmd1_start);
    } else {
        char **cmd2_arguments = arguments + index_cmd2_start;
        return execute_command(cmd2_arguments, taille - index_cmd2_start);
    }

    return 0;
}

// Fonction pour gérer une commande "for" sur un répertoire
int my_for(char **arguments, size_t taille) {
    if (verif_arguments(arguments, taille) != 0) {
        return 1;
    }

    size_t j = 0;
    char **tableau = recuperation_option(arguments, taille, &j, 5);
    if (tableau == NULL) {
        perror("tableau NULL");
        return 1;
    }

    DIR *dirp = opendir(arguments[3]);
    if (dirp == NULL) {
        perror("Erreur lors de l'ouverture du répertoire");
        free(tableau);
        return 1;
    }

    struct dirent *entry;
    char path[PATH_MAX];

    while ((entry = readdir(dirp)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
            if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX) {
                perror("Chemin trop long");
                continue;
            }

            char *dynamic_path = strdup(path);
            if (dynamic_path == NULL) {
                perror("Erreur d'allocation mémoire");
                continue;
            }

            tableau[j] = dynamic_path;
            int result = execute_command(tableau, j);  // Passer `j` comme taille ici
            if (result != 0) {
                perror("Erreur lors de l'exécution de la commande");
            }
            free(dynamic_path);
        }
    }

    free(tableau);
    closedir(dirp);
    return 0;
}
