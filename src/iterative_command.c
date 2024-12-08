#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <limits.h>
#include <errno.h>
#include "external_command.h"
#include "internal_command.h"
#include "shell.h"
#include "pipelines.h"
#include "redirection.h"

// Fonction qui vérifie si une chaîne de caractères se termine par une extension 
int se_termine_par(const char *str, const char *suffixe) {
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffixe);
    return (str_len >= suffix_len) && (strcmp(str + str_len - suffix_len, suffixe) == 0);
}

// Vérifie si les arguments sont corrects
int verif_arguments(char **arguments, size_t taille)
{
    if (taille < 8) { // 8 car il faut au moins 8 arguments pour la commande "for"
        perror("taille");
        return 1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[4], "{") != 0 || strcmp(arguments[taille - 1], "}") != 0) {
        perror("Arguments");
        return 1;
    }
    return 0;
}

// Récupère les options de la commande
char **recuperation_option(char **arguments, size_t taille, size_t *index)
{
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *)); // Allocation mémoire pour le tableau
    if (tableau == NULL) { // Erreur d'allocation mémoire
        perror("tableau NULL");
        return NULL;
    }

    tableau[0] = arguments[5]; // On récupère la commande
    size_t j = 1;
    for (size_t i = 6; i < taille - 2; i++) { // On récupère les options
        tableau[j++] = arguments[i];
    }
    *index = j; // On met à jour l'index
    return tableau; // On retourne le tableau
}

int my_for(char **arguments, size_t taille) {
    // Vérification des arguments
    if (verif_arguments(arguments, taille) != 0) {
        return 1;
    }

    size_t j = 0;
    char **tableau = recuperation_option(arguments, taille, &j); // Récupère les options
    if (tableau == NULL) {
        perror("tableau NULL");
        return 1;
    }

    // Variables pour les options
    int inclure_fichiers_caches = 0;
    char *filtre_extension = NULL;
    // Variables inutilisées supprimées : int recursive = 0, int nombre_max_processus = 0, int processus_actuels = 0

    // Traitement des options
    for (size_t i = 7; i < taille - 2; i++) {
        if (strcmp(arguments[i], "-A") == 0) {
            inclure_fichiers_caches = 1;  // Inclure les fichiers cachés
        } else if (strcmp(arguments[i], "-e") == 0) {
            filtre_extension = arguments[i + 1];  // Filtre par extension
        }
    }

    // Ouvrir le répertoire
    DIR *dirp = opendir(arguments[3]);
    if (dirp == NULL) {
        perror("Erreur lors de l'ouverture du répertoire");
        free(tableau);
        return 1;
    }

    struct dirent *entry;
    char path[PATH_MAX];

    // Parcours des fichiers dans le répertoire
    while ((entry = readdir(dirp)) != NULL) {
        if (!inclure_fichiers_caches && entry->d_name[0] == '.') {
            continue;  // Ignore les fichiers cachés si l'option -A n'est pas activée
        }

        // Appliquer le filtre d'extension si -e EXT est spécifié
        if (filtre_extension && !se_termine_par(entry->d_name, filtre_extension)) {
            continue;
        }

        // Construire le chemin complet du fichier
        if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX) {
            perror("Chemin trop long");
            continue;
        }

        // Exécution de la commande pour ce fichier
        tableau[j] = path;
        execute_command(tableau, j);  // Exécuter la commande pour ce fichier
    }

    closedir(dirp);  // Fermeture du répertoire
    free(tableau);   // Libération de la mémoire
    return 0;
}
