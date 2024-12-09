#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h> 
#include <sys/wait.h> 
#include <limits.h>
#include <errno.h>

#include "shell.h"

#define BUFFER_SIZE 1024

// Fonction qui vérifie si une chaîne de caractères se termine par une extension 
int se_termine_par(const char *str, const char *suffixe) {
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffixe);
    return (str_len >= suffix_len) && (strcmp(str + str_len - suffix_len, suffixe) == 0);
}

// Vérifie si les arguments sont corrects
int verif_arguments(char **arguments, size_t taille) {
    if (taille < 8) { 
        fprintf(stderr, "Erreur : nombre d'arguments insuffisant\n");
        return 1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[4], "{") != 0 || strcmp(arguments[taille - 1], "}") != 0) {
        fprintf(stderr, "Erreur : Arguments invalides\n");
        return 1;
    }
    return 0;
}

// Récupère les options de la commande
char **recuperation_option(char **arguments, size_t taille, size_t *index) {
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *)); 
    if (tableau == NULL) {
        perror("tableau NULL");
        return NULL;
    }

    tableau[0] = arguments[5]; // On récupère la commande
    size_t j = 1;
    for (size_t i = 6; i < taille - 2; i++) {
        tableau[j++] = arguments[i];
    }
    *index = j;
    return tableau;
}

// Fonction qui exécute la commande for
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

    int inclure_fichiers_caches = 0;
    int recursive = 0;
    char *filtre_extension = NULL; 
    int nombre_max_processus = 0;
    int processus_actuels = 0;

    for (size_t i = 7; i < taille - 2; i++) {
        if (strcmp(arguments[i], "-A") == 0) {
            inclure_fichiers_caches = 1; 
        } else if (strcmp(arguments[i], "-r") == 0) {
            recursive = 1;  
        } else if (strcmp(arguments[i], "-e") == 0) {
            filtre_extension = arguments[i + 1]; 
        } else if (strcmp(arguments[i], "-p") == 0) {
            nombre_max_processus = atoi(arguments[i + 1]);
        }
    }

    DIR *dirp = opendir(arguments[3]);
    if (dirp == NULL) {
        perror("Erreur lors de l'ouverture du répertoire\n");
        free(tableau);
        return 1;
    }

    struct dirent *entry;
    char path[PATH_MAX];

    if (recursive) {
        while ((entry = readdir(dirp)) != NULL) {
            if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
                if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX) {
                    perror("Chemin trop long");
                    continue;
                }

                struct stat st;
                if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
                    char *sous_repertoire[] = {arguments[0], "for", "in", path, arguments[4], tableau[0], NULL};
                    my_for(sous_repertoire, taille);
                }
            }
        }
    } else {
        while ((entry = readdir(dirp)) != NULL) {
            if (!inclure_fichiers_caches && entry->d_name[0] == '.') {
                continue;
            }

            if (filtre_extension && !se_termine_par(entry->d_name, filtre_extension)) {
                continue;
            }

            if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX) {
                perror("Chemin trop long");
                continue;
            }

            if (nombre_max_processus > 0) {
                if (processus_actuels >= nombre_max_processus) {
                    waitpid(-1, NULL, 0);
                    processus_actuels--;
                }

                pid_t pid = fork();
                if (pid == 0) {
                    tableau[j] = path;
                    execute_command(tableau, j);
                    exit(0);
                } else {
                    processus_actuels++;
                }
            } else {
                tableau[j] = path;
                execute_command(tableau, j);
            }
        }
    }

    for (int i = 0; i < processus_actuels; i++) {
        waitpid(-1, NULL, 0);
    }

    free(tableau);
    closedir(dirp);
    return 0;
}
