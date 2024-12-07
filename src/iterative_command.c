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

// Fonction qui vérifie si une chaîne de caractères se termine par une extension 
int se_termine_par(const char *str, const char *suffixe) {
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffixe);
    return (str_len >= suffix_len) && (strcmp(str + str_len - suffix_len, suffixe) == 0);
}
// Vérifie si les arguments sont corrects
int verif_arguments(char **arguments, size_t taille)
{

    if (taille < 8) // 8 car il faut au moins 8 arguments pour la commande for->Erreur
    {
        perror("taille");
        return 1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[4], "{") != 0 || strcmp(arguments[taille - 1], "}") != 0) //Si les arguments ne sont pas corrects->Erreur
    {
        perror("Arguments");
        return 1;
    }
    return 0;
}

// Récupère les options de la commande
char **recuperation_option(char **arguments, size_t taille, size_t *index)
{
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *)); //Allocation mémoire pour le tableau
    if (tableau == NULL) //Erreur d'allocation mémoire
    {
        perror("tableau NULL");
        return NULL;
    }


    tableau[0] = arguments[5]; //On récupère la commande
    size_t j = 1; 


    for (size_t i = 6; i < taille - 2; i++) //On récupère les options
    {
        tableau[j++] = arguments[i];
    }
    *index = j; //On met à jour l'index
    return tableau; //On retourne le tableau
}

// Fonction qui exécute la commande for
int my_for(char **arguments, size_t taille)
{
    if (verif_arguments(arguments, taille) != 0) //On vérifie les arguments
    {
        return 1;
    }
    size_t j=0;
char **tableau=recuperation_option(arguments,taille,&j); //On récupère les options
    if (tableau == NULL)
    {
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

    DIR *dirp = opendir(arguments[3]); //On ouvre le répertoire
    if (dirp == NULL) //Erreur lors de l'ouverture du répertoire
    {
        perror("Erreur lors de l'ouverture du répertoire\n");
        free(tableau); //On libère le tableau
        return 1;
    }

    struct dirent *entry; //On crée une structure dirent
    char path[PATH_MAX];
// rajouter la version recursive
    while ((entry = readdir(dirp)) != NULL) //On lit le répertoire
    {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) //On vérifie si le nom du fichier est différent de "." et ".."
        {
            if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX) //On vérifie si le chemin est trop long
            {
                perror("Chemin trop long");
                continue;
            }

            char *dynamic_path = strdup(path); //On copie le chemin
            if (dynamic_path == NULL) //Erreur lors de l'allocation mémoire
            {
                perror("Erreur d'allocation mémoire pour chemin\n");
                continue;
            }

            tableau[j] = dynamic_path; //On met à jour le tableau
            int result = execute_command(tableau, j); //On exécute la commande
            if (result != 0) //Erreur lors de l'exécution de la commande
            {
                perror("Erreur lors de l'exécution de la commande\n");
            }
            free(dynamic_path); //On libère le chemin
        }
    }

    free(tableau); //On libère le tableau
    closedir(dirp); //On ferme le répertoire

    return 0;
}