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

#define TAILLE_BUFFER 1024

// Fonction qui vérifie si une chaîne de caractères se termine par une extension 
int se_termine_par(const char *str, const char *suffixe) {
    size_t longueur_str = strlen(str);
    size_t longueur_suffixe = strlen(suffixe);
    return (longueur_str >= longueur_suffixe) && (strcmp(str + longueur_str - longueur_suffixe, suffixe) == 0);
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

// Récupère les options de la commande "for"
char **recuperation_option(char **arguments, size_t taille, size_t *index) {
    char **tableau = malloc(TAILLE_BUFFER * sizeof(char *)); 
    if (tableau == NULL) {
        perror("tableau NULL");
        return NULL;
    }

    tableau[0] = arguments[5];  
    size_t j = 1;
    for (size_t i = 6; i < taille - 2; i++) { 
        tableau[j++] = arguments[i];
    }
    *index = j;
    return tableau;
}

// Fonction pour exécuter la commande sur chaque fichier
int execute_command_for_file(char **arguments, size_t taille, const char *fichier) {
    arguments[3] = (char *)fichier; 
    return execute_command(arguments, taille); 
}

// Fonction pour traiter récursivement les répertoires
int traiter_repertoire_recursivement(char **arguments, size_t taille, const char *repertoire, int inclure_fichiers_caches, int recursive, char *filtre_extension) {
    DIR *dirp = opendir(repertoire);
    if (dirp == NULL) {
        perror("Erreur lors de l'ouverture du répertoire");
        return 1;
    }

    struct dirent *entry;
    char chemin[PATH_MAX];
    while ((entry = readdir(dirp)) != NULL) {
        // Ignorer les fichiers cachés si l'option -A n'est pas activée
        if (!inclure_fichiers_caches && entry->d_name[0] == '.') {
            continue;
        }

        // Appliquer le filtre d'extension si -e EXT est spécifié
        if (filtre_extension && !se_termine_par(entry->d_name, filtre_extension)) {
            continue;
        }

        // Construire le chemin du fichier
        if (snprintf(chemin, sizeof(chemin), "%s/%s", repertoire, entry->d_name) >= PATH_MAX) {
            perror("Chemin trop long");
            continue;
        }

        // Si l'option -r est activée et qu'il s'agit d'un répertoire, traiter récursivement
        struct stat st;
        if (recursive && stat(chemin, &st) == 0 && S_ISDIR(st.st_mode)) {
            // Traiter les sous-répertoires récursivement
            char *sous_repertoire[] = {arguments[0], "for", "in", chemin, arguments[4], arguments[5], NULL};
            traiter_repertoire_recursivement(sous_repertoire, taille, chemin, inclure_fichiers_caches, recursive, filtre_extension);
        } else {
            execute_command_for_file(arguments, taille, entry->d_name);
        }
    }

    closedir(dirp);
    return 0;
}

// Fonction principale pour gérer la commande "for"
int my_for(char **arguments, size_t taille) {
    // Vérification des arguments de la commande "for"
    if (verif_arguments(arguments, taille) != 0) {
        return 1;
    }

    size_t j = 0;
    char **tableau = recuperation_option(arguments, taille, &j); 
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
            inclure_fichiers_caches = 1;  
        } else if (strcmp(arguments[i], "-r") == 0) {
            recursive = 1;  
        } else if (strcmp(arguments[i], "-e") == 0) {
            filtre_extension = arguments[i + 1];  
        } else if (strcmp(arguments[i], "-p") == 0) {
            nombre_max_processus = atoi(arguments[i + 1]);  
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
    char chemin[PATH_MAX];

    // Vérification et utilisation de la variable recursive
    if (recursive) {
        // Traiter les sous-répertoires récursivement
        traiter_repertoire_recursivement(arguments, taille, arguments[3], inclure_fichiers_caches, recursive, filtre_extension);
    } else {
        // Traiter les fichiers du répertoire sans récursivité
        while ((entry = readdir(dirp)) != NULL) {
            // Ignorer les fichiers cachés si l'option -A n'est pas activée
            if (!inclure_fichiers_caches && entry->d_name[0] == '.') {
                continue;
            }

            // Appliquer le filtre d'extension si -e EXT est spécifié
            if (filtre_extension && !se_termine_par(entry->d_name, filtre_extension)) {
                continue;
            }

            if (snprintf(chemin, sizeof(chemin), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX) {
                perror("Chemin trop long");
                continue;
            }

            // Si l'option -p est activée, gérer les processus parallèles
            if (nombre_max_processus > 0) {
                if (processus_actuels >= nombre_max_processus) {
                    waitpid(-1, NULL, 0);  // Attendre qu'un processus fils se termine
                    processus_actuels--;   // Décrémenter le nombre de processus en cours
                }

                pid_t pid = fork();
                if (pid == 0) {
                    tableau[j] = chemin;
                    execute_command_for_file(tableau, j, entry->d_name);
                    exit(0); 
                } else {
                    // Dans le processus parent, incrémenter le compteur de processus en cours
                    processus_actuels++;
                }
            } else {
                tableau[j] = chemin;
                execute_command_for_file(tableau, j, entry->d_name);
            }
        }
    }

    // Attendre la fin de tous les processus parallèles
    for (int i = 0; i < processus_actuels; i++) {
        waitpid(-1, NULL, 0);
    }

    closedir(dirp);
    free(tableau);
    return 0;
}
