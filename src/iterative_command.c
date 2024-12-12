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

// Fonction pour vérifier les options 
void analyser_options(char **arguments, size_t taille, int *inclure_fichiers_caches, int *recursive, char **filtre_extension, int *nombre_max_processus) {
    for (size_t i = 7; i < taille - 2; i++) {
        if (strcmp(arguments[i], "-A") == 0) {
            *inclure_fichiers_caches = 1;  // Inclure les fichiers cachés
        } else if (strcmp(arguments[i], "-r") == 0) {
            *recursive = 1;  // Activer la récursion
        } else if (strcmp(arguments[i], "-e") == 0) {
            *filtre_extension = arguments[i + 1];  // Filtrer  extension
        } else if (strcmp(arguments[i], "-p") == 0) {
            *nombre_max_processus = atoi(arguments[i + 1]);
        }
    }
}

// Fonction pour vérifier si un fichier correspond à l'extension
int correspond_extension(const char *fichier, char *extension) {
    if (extension == NULL) return 1;  // Si aucune extension tous les fichiers sont valides
    return (strstr(fichier, extension) != NULL);  // Vérifie si extension dans le nom du fichier
}

// Fonction pour exécuter la commande pour un fichier 
void executer_commande(char **arguments, const char *fichier, size_t taille) {
    arguments[3] = (char *)fichier;  
    execute_command(arguments, taille); 
}

// Fonction pour gérer processus paralelles
void gerer_processus_parallèles(int *processus_actuels, int nombre_max_processus, char **arguments, const char *fichier, size_t taille) {
    if (*processus_actuels >= nombre_max_processus) {
        waitpid(-1, NULL, 0);  
        (*processus_actuels)--; 
    }

    pid_t pid = fork();
    if (pid == 0) {
        executer_commande(arguments, fichier, taille);
        exit(0);
    } else {
        (*processus_actuels)++;
    }
}

// Fonction parcourir fichiers dans un répertoire 
void parcourir_repertoire(char **arguments, size_t taille, const char *repertoire, int inclure_fichiers_caches, int recursive, char *filtre_extension, int nombre_max_processus) {
    DIR *dirp = opendir(repertoire);
    if (dirp == NULL) {
        perror("Errer lors de l'ouverture du répertoire");
        return;
    }

    struct dirent *entry;
    char chemin[PATH_MAX];
    int processus_actuels = 0;

    while ((entry = readdir(dirp)) != NULL) {
        if (!correspond_extension(entry->d_name, filtre_extension)) {
            continue;
        }

        // Ignorer fichiers cachés si option -A  pas activée
        if (!inclure_fichiers_caches && entry->d_name[0] == '.') {
            continue;
        }

        snprintf(chemin, sizeof(chemin), "%s/%s", repertoire, entry->d_name);

        // Si répertoire et que option -r on entre dans le répertoire
        struct stat st;
        if (recursive && stat(chemin, &st) == 0 && S_ISDIR(st.st_mode)) {
            parcourir_repertoire(arguments, taille, chemin, inclure_fichiers_caches, recursive, filtre_extension, nombre_max_processus);  // Appel récursif
        } else {
            executer_commande(arguments, chemin, taille);
        }

        // si l'option -p  activée regarder processus paralelles
        if (nombre_max_processus > 0) {
            gerer_processus_parallèles(&processus_actuels, nombre_max_processus, arguments, chemin, taille);
        }
    }

    for (int i = 0; i < processus_actuels; i++) {
        waitpid(-1, NULL, 0);
    }

    closedir(dirp);
}

// Fonction principale pour gérer la commande "for"
int my_for(char **arguments, size_t taille) {
    if (taille < 8) {
        fprintf(stderr, "Erreur : nombre d'arguments insuffisant\n");
        return 1;
    }

    // Variables pour les options
    int inclure_fichiers_caches = 0;  
    int recursive = 0;                
    char *filtre_extension = NULL;    
    int nombre_max_processus = 0;     

    analyser_options(arguments, taille, &inclure_fichiers_caches, &recursive, &filtre_extension, &nombre_max_processus);
    parcourir_repertoire(arguments, taille, arguments[3], inclure_fichiers_caches, recursive, filtre_extension, nombre_max_processus);

    return 0;
}
