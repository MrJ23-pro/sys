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

int verif_arguments(char **arguments, size_t taille)
{

    if (taille < 8)
    {
        perror("taille");
        return 1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[4], "{") != 0 || strcmp(arguments[taille - 1], "}") != 0)
    {
        perror("Arguments");
        return 1;
    }
    return 0;
}

char **recuperation_option(char **arguments, size_t taille, size_t *index)
{
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *));
    if (tableau == NULL)
    {
        perror("tableau NULL");
        return NULL;
    }

    tableau[0] = arguments[5];
    size_t j = 1;

    for (size_t i = 6; i < taille - 2; i++)
    {
        tableau[j++] = arguments[i];
    }
    *index = j;
    return tableau;
}

int my_for(char **arguments, size_t taille)
{
    if (verif_arguments(arguments, taille) != 0)
    {
        return 1;
    }
    size_t j=0;
char **tableau=recuperation_option(arguments,taille,&j);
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
                perror("Erreur d'allocation mémoire pour chemin\n");
                continue;
            }

            tableau[j] = dynamic_path;
            int result = execute_command(tableau, j);
            if (result != 0)
            {
                perror("Erreur lors de l'exécution de la commande\n");
            }
            free(dynamic_path);
        }
    }

    free(tableau);
    closedir(dirp);

    return 0;
}