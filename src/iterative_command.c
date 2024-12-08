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

// Fonction qui exécute la commande for
int my_for(char **arguments, size_t taille)
{
    if (verif_arguments(arguments, taille) != 0) {
        return 1;
    }

    size_t j = 0;
    char **tableau = recuperation_option(arguments, taille, &j); // On récupère les options
    if (tableau == NULL) {
        perror("tableau NULL");
        return 1;
    }

    // Variables pour les options
    int inclure_fichiers_caches = 0;  
    int recursive = 0;              
    char *filtre_extension = NULL;    
    int nombre_max_processus = 0;     
    int processus_actuels = 0;       

    // Parcours des options
    for (size_t i = 7; i < taille - 2; i++) {
        if (strcmp(arguments[i], "-A") == 0) {
            inclure_fichiers_caches = 1;  // Inclure fichiers cachés
        } else if (strcmp(arguments[i], "-r") == 0) {
            recursive = 1;  // Parcours récursif des répertoires
        } else if (strcmp(arguments[i], "-e") == 0) {
            filtre_extension = arguments[i + 1];  // Récupérer extension
        } else if (strcmp(arguments[i], "-p") == 0) {
            nombre_max_processus = atoi(arguments[i + 1]);  // Nombre max de processus
        }
    }

    // Ouvrir le répertoire
    DIR *dirp = opendir(arguments[3]); // On ouvre le répertoire
    if (dirp == NULL) { // Erreur lors de l'ouverture du répertoire
        perror("Erreur lors de l'ouverture du répertoire\n");
        free(tableau); // On libère le tableau
        return 1;
    }

    struct dirent *entry; // On crée une structure dirent
    char path[PATH_MAX];   // Déclare le tableau pour le chemin

    // Version récursive
    if (recursive) {
        while ((entry = readdir(dirp)) != NULL) { // On lit le répertoire
            if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) { // Vérifie si ce n'est pas "." ou ".."
                if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX) { // Vérifie si le chemin est trop long
                    perror("Chemin trop long");
                    continue;
                }

                // Si l'option -r est activée, on explore les sous-répertoires
                struct stat st;
                if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
                    // Appel récursif pour explorer les sous-répertoires
                    char *sous_repertoire[] = {arguments[0], "for", "in", path, arguments[4], tableau[0], NULL};
                    my_for(sous_repertoire, taille);  // Appel récursif pour traiter les sous-répertoires
                }
            }
        }
    } else {
        // Parcours des fichiers du répertoire
        while ((entry = readdir(dirp)) != NULL) {
            // Ignore fichiers cachés si l'option -A n'est pas activée
            if (!inclure_fichiers_caches && entry->d_name[0] == '.') {
                continue;
            }

            // Appliquer le filtre d'extension si -e EXT est spécifié
            if (filtre_extension && !se_termine_par(entry->d_name, filtre_extension)) {
                continue;
            }

            // Construire le chemin du fichier
            if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX) {
                perror("Chemin trop long");
                continue;
            }

            // Si l'option -p est activée, gérer les processus parallèles
            if (nombre_max_processus > 0) {
                if (processus_actuels >= nombre_max_processus) {
                    waitpid(-1, NULL, 0); // Attente d'un processus fils
                    processus_actuels--;
                }

                pid_t pid = fork();
                if (pid == 0) {
                    // Exécuter la commande pour ce fichier
                    tableau[j] = path; // Modifier tableau pour exécuter la commande sur ce fichier
                    execute_command(tableau, j);
                    exit(0);
                } else {
                    processus_actuels++;
                }
            } else {
                tableau[j] = path; // Ajouter le chemin du fichier au tableau
                execute_command(tableau, j); // Exécuter la commande pour ce fichier
            }
        }
    }

    // Attendre que tous les processus parallèles se terminent
    for (int i = 0; i < processus_actuels; i++) {
        waitpid(-1, NULL, 0);
    }

    free(tableau);  // Libération de la mémoire
    closedir(dirp);  // Fermeture du répertoire
    return 0;
}
