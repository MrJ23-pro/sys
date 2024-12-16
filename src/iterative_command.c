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
    if (taille < 8) { 
        perror("taille");
        return 1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[4], "{") != 0 || strcmp(arguments[taille - 1], "}") != 0) {
        perror("Arguments");
        return 1;
    }
    return 0;
}

// Récupère les options de la commande "for"
char **recuperation_option(char **arguments, size_t taille, size_t *index) {
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *)); // Allocation mémoire pour le tableau
    if (tableau == NULL) { // Erreur d'allocation mémoire
        perror("tableau NULL");
        return NULL;
    }

    tableau[0] = arguments[5];  // La commande après "in"
    size_t j = 1;

    for (size_t i = 6; i < taille - 2; i++) {  // Copier les options
        tableau[j++] = arguments[i];
    }
    *index = j;     // On met à jour l'index
    return tableau; // On retourne le tableau
}

// Fonction qui exécute la commande
int execute_command(char **arguments) {
    pid_t pid = fork();

    if (pid == 0) {
        // Dans le processus enfant
        execvp(arguments[0], arguments);
        exit(1);  // Si execvp échoue, on quitte avec un code d'erreur
    } else if (pid > 0) {
        // Dans le processus parent
        waitpid(pid, NULL, 0);  // Attendre la fin du processus enfant
    } else {
        // Si fork() échoue
        perror("Erreur lors de fork");
        return -1;
    }
    return 0;
}

// Fonction pour exécuter des commandes séparées par ;
int executer_commandes_structures(char **arguments, size_t taille) {
    size_t i = 0;
    while (i < taille) {
        if (strcmp(arguments[i], ";") == 0) {
            // Exécuter la commande précédente
            arguments[i] = NULL;  // On termine la commande précédente
            if (execute_command(arguments) == -1) return -1;  // Exécuter la commande et vérifier l'exécution
            i++;  // Passer à la commande suivante après le ";"
        } else {
            i++;
        }
    }
    return 0;
}

// Fonction pour exécuter une commande de type if (TEST { CMD })
int executer_if(char **arguments, size_t taille) {
    size_t index_test_end = 3;  // Exemple, après le mot "if", TEST commence après le premier argument
    char **test_arguments = malloc(index_test_end * sizeof(char *));
    memcpy(test_arguments, arguments + 1, index_test_end * sizeof(char *));  // Copier TEST dans le tableau

    int test_result = execute_command(test_arguments);
    if (test_result == 0) {
        // Si TEST réussit (code de retour 0), exécuter CMD
        char **cmd_arguments = arguments + index_test_end + 1;  // CMD après TEST
        return execute_command(cmd_arguments);
    }

    return 0;
}

// Fonction pour exécuter une commande de type if (TEST { CMD1 } else { CMD2 })
// Exécute TEST, et en fonction du résultat, exécute CMD1 ou CMD2
int executer_if_else(char **arguments, size_t taille) {
    size_t index_test_end = 3;  // Exemple, après le mot "if", TEST commence après le premier argument
    char **test_arguments = malloc(index_test_end * sizeof(char *));
    memcpy(test_arguments, arguments + 1, index_test_end * sizeof(char *));  // Copier TEST dans le tableau

    int test_result = execute_command(test_arguments);
    size_t index_cmd1_start = index_test_end + 2;  // Après { CMD1 }
    size_t index_cmd2_start = taille - 1;  // La fin de CMD2

    if (test_result == 0) {
        // Si TEST réussi, on exécute CMD1
        char **cmd1_arguments = arguments + index_cmd1_start;
        return execute_command(cmd1_arguments);
    } else {
        // Si TEST échoue, on exécute CMD2
        char **cmd2_arguments = arguments + index_cmd2_start;
        return execute_command(cmd2_arguments);
    }

    return 0;
}

// Fonction pour gérer une commande "for" sur un répertoire
int my_for(char **arguments, size_t taille) {
    if (verif_arguments(arguments, taille) != 0) {
        return 1;
    }

    size_t j = 0;
    char **tableau = recuperation_option(arguments, taille, &j); 
    if (tableau == NULL) {
        perror("tableau NULL");
        return 1;
    }

    DIR *dirp = opendir(arguments[3]); // Ouvrir le répertoire
    if (dirp == NULL) { 
        perror("Erreur lors de l'ouverture du répertoire");
        free(tableau);
        return 1;
    }

    struct dirent *entry;
    char path[PATH_MAX];

    while ((entry = readdir(dirp)) != NULL) { // Lire le répertoire
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) { 
            if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX) {
                perror("Chemin trop long");
                continue;
            }

            char *dynamic_path = strdup(path); // Copier le chemin
            if (dynamic_path == NULL) {
                perror("Erreur d'allocation mémoire");
                continue;
            }

            tableau[j] = dynamic_path;  // Mettre à jour le tableau
            int result = execute_command(tableau);  // Exécuter la commande
            if (result != 0) {
                perror("Erreur lors de l'exécution de la commande");
            }
            free(dynamic_path);  // Libérer la mémoire
        }
    }

    free(tableau);
    closedir(dirp);
    return 0;
}
