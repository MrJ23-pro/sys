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


// Vérifie si les arguments sont corrects
int verif_arguments(char **arguments, size_t taille)
{
    if (taille < 8) // 8 car il faut au moins 8 arguments pour la commande for->Erreur
    {
        perror("taille");
        return 1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[4], "{") != 0 || strcmp(arguments[taille - 1], "}") != 0) // Si les arguments ne sont pas corrects->Erreur
    {
        perror("Arguments");
        return 1;
    }
    return 0;
}

// Récupère les options de la commande
char **recuperation_option(char **arguments, size_t taille, size_t *index)
{
    
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *)); // Allocation mémoire pour le tableau
    if (tableau == NULL)                                   // Erreur d'allocation mémoire
    {
        perror("tableau NULL");
        return NULL;
    }

    tableau[0] = arguments[5]; // On récupère la commande
    size_t j = 1;

    for (size_t i = 6; i < taille - 2; i++) // On récupère les options
    {
        tableau[j++] = arguments[i];
    }
    *index = j;     // On met à jour l'index
    return tableau; // On retourne le tableau
}

// Fonction qui exécute la commande for
int my_for(char **arguments, size_t taille)
{
    
    if (verif_arguments(arguments, taille) != 0) 
    {
        return 1;
    }
    
    size_t j = 0;
    char **tableau = recuperation_option(arguments, taille, &j);
    if (tableau == NULL)
    {
        perror("tableau NULL");
        return 1;
    }

    DIR *dirp = opendir(arguments[3]);
    
    if (dirp == NULL)
    {
        perror("Erreur lors de l'ouverture du répertoire\n");
        free(tableau);
        return 1;
    }

    struct dirent *entry;
    char path[PATH_MAX];
   
    while ((entry = readdir(dirp)) != NULL)
    {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0 && 
    entry->d_name[0] != '.' )
        {
            if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX)
            {
                perror("Chemin trop long");
                continue;
            }
             // Vérifier si l'entrée est un répertoire
       

            char *dynamic_path = strdup(path);
            if (dynamic_path == NULL)
            {
                perror("Erreur d'allocation mémoire pour chemin\n");
                continue;
            }

            // Traitement des arguments contenant $F
          for (size_t i = 5; i < taille - 1; i++) {
             char *arg = arguments[i];
            char *pos;
    // Chercher un $ suivi de n'importe quel caractère
            while ((pos = strchr(arg, '$')) != NULL && *(pos + 1) != '\0') {
            char *new_arg = malloc(PATH_MAX);
            if (new_arg == NULL) {
                perror("Erreur d'allocation mémoire");
                free(dynamic_path);
                continue;
         }
        
        // Copie la partie avant $
        strncpy(new_arg, arg, pos - arg);
        new_arg[pos - arg] = '\0';
        // Ajoute le chemin
        strcat(new_arg, dynamic_path);
        // Ajoute le reste de l'argument après le caractère qui suit $
        strcat(new_arg, pos + 2);
        arg = new_arg;
    }
    tableau[i - 5] = strdup(arg);
}

            tableau[j + 1] = NULL;
            
            int result = execute_command(tableau, j);
            if (result != 0)
            {
                perror("Erreur lors de l'exécution de la commande\n");
            }

            // Libération de la mémoire
            for (size_t i = 0; i < j; i++) {
                free(tableau[i]);
            }
            free(dynamic_path);
        }
    }

    free(tableau);
    closedir(dirp);
    
    
    return 0;
}