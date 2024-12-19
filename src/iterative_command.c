#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <limits.h>
#include "external_command.h"
#include "internal_command.h"
#include "shell.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>
//#include "commande_struct.h"
//#include "ifcommande.h"
#include <stdbool.h>

#define BUFFER_SIZE 1024

// Structure pour gérer les options 'for'
typedef struct {
    bool opt_A;  // Option -A (inclure fichiers cachés)
    bool opt_r;  // Option -r (récursif)
    char *opt_e; // Option -e (extension)
    char opt_t;  // Option -t (type de fichier)
    int opt_p;   // Option -p (parallèle)
} ForOptions;

// Vérifie si les arguments sont corrects et détermine l'index
int verif_arguments(char **arguments, size_t taille) {
    if (taille < 8) {
        fprintf(stderr, "Erreur : nombre d'arguments insuffisant.\n");
        return 1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[taille - 1], "}") != 0) {
        fprintf(stderr, "Erreur : syntaxe invalide.\n");
        return 1;
    }

    // Recherche de l'index où '{' apparaît
    size_t index = 0;
    for (size_t i = 3; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) {
            index = i + 1; // Position après '{'
            break;
        }
    }

    // Si '{' n'a pas été trouvé
    if (index == 0 || index >= taille - 1) {
        fprintf(stderr, "Erreur : '{' manquant ou mal placé.\n");
        return 1;
    }

    return index; // Retourne l'index où les éléments commencent
}

// Fonction qui récupère les options pour "for"
char **recuperation_option(char **arguments, size_t taille, size_t *index, int indexArgument) {
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *)); // Allocation mémoire pour le tableau
    if (tableau == NULL) {
        perror("tableau NULL");
        return NULL;
    }

    tableau[0] = arguments[indexArgument]; // On récupère la commande après "in"
    size_t j = 1;
    int k = indexArgument + 1;

    for (size_t i = k; i < taille - 2; i++) { // On récupère les options
        tableau[j++] = arguments[i];
    }

    *index = j; // On met à jour l'index
    return tableau; // On retourne le tableau
}

// Fonction pour exécuter les commandes avec un point-virgule ';'
int executer_commandes_structures(char **arguments, size_t taille) {
    size_t i = 0;
    char *command[taille];
    size_t j = 0;

    while (i < taille) {
        if (strcmp(arguments[i], ";") == 0) {
            command[j] = NULL;  // Terminer la commande actuelle
            if (execute_command(command) == -1) return -1;  // Exécuter la commande et vérifier l'exécution
            j = 0;  // Réinitialiser l'index pour la prochaine commande
        } else {
            command[j++] = arguments[i];  // Ajouter l'argument à la commande en cours
        }
        i++;
    }

    // Exécuter la dernière commande s'il y en a une
    if (j > 0) {
        command[j] = NULL;  // Terminer la commande finale
        if (execute_command(command) == -1) return -1;
    }

    return 0;
}

// Fonction pour exécuter une commande de type 'for' sur un répertoire
int my_for(char **arguments, size_t taille) {
    if (verif_arguments(arguments, taille) != 0) {
        return 1;
    }

    size_t j = 0;
    char **tableau = recuperation_option(arguments, taille, &j, 5);  // On commence à l'index 5 pour récupérer les options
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
