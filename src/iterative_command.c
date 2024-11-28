#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <limits.h>
#include "external_command.h"
#include "internal_command.h"







int verif_arguments(char **arguments,size_t taille){

       if (taille < 8)
    {
        printf("Erreur : arguments insuffisants\n");
        return 1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[4], "{") != 0 || strcmp(arguments[taille - 1], "}") != 0)
    {
        printf("Erreur : syntaxe invalide\n");
        return 1;
    }
    return 0;
}


char **recuperation_option (char **arguments,size_t taille){
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *));
    if (tableau == NULL)
    {
        printf("Erreur d'allocation mémoire pour tableau\n");
        return 1;
    }

    tableau[0] = arguments[5];
    int j = 1;

    for (size_t i = 6; i < taille - 2; i++)
    {
        tableau[j++] = arguments[i];
    }
    return tableau;


}

    






int my_for(char **arguments, size_t taille)
{
      if (taille < 8)
    {
        printf("Erreur : arguments insuffisants\n");
        return 1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[4], "{") != 0 || strcmp(arguments[taille - 1], "}") != 0)
    {
        printf("Erreur : syntaxe invalide\n");
        return 1;
    }
    

       char **tableau = malloc(BUFFER_SIZE * sizeof(char *));
    if (tableau == NULL)
    {
        printf("Erreur d'allocation mémoire pour tableau\n");
        return 1;
    }

    tableau[0] = arguments[5];
    int j = 1;

    for (size_t i = 6; i < taille - 2; i++)
    {
        tableau[j++] = arguments[i];
    }
    


    
    DIR *dirp = opendir(arguments[3]);
    if (dirp == NULL)
    {
        printf("Erreur lors de l'ouverture du répertoire\n");
        free(tableau);
        return 1;
    }

    struct dirent *entry;
    char path[PATH_MAX];

    while ((entry = readdir(dirp)) != NULL)
    {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
        {
            if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX)
            {
                perror("Chemin trop long");
                continue;
            }

            char *dynamic_path = strdup(path);
            if (dynamic_path == NULL)
            {
                printf("Erreur d'allocation mémoire pour chemin\n");
                continue;
            }

            tableau[j] = dynamic_path;

            if ((strcmp(tableau[0], "cd")==0)){
                if (mon_cd(tableau) != 0)
                {
    
                    printf("Erreur lors de l'exécution de la commande pour : %s\n", dynamic_path);
                }
            }
            else if ((strcmp(tableau[0], "pwd")==0)){
                
                if (mon_pwd() != 0)
                {
                    printf("Erreur lors de l'exécution de la commande pour : %s\n", dynamic_path);
                }
            }
           
            else if ((strcmp(tableau[0], "ftype")==0)){
            
                ftype(tableau,j);
                
            }
            else  {
             if (commande_externe(tableau) == 1)
            {
                printf("Erreur lors de l'exécution de la commande pour : %s\n", dynamic_path);
            }

            free(dynamic_path);
        }
            }
    }

   
    free(tableau);
    closedir(dirp);

    return 0;
}