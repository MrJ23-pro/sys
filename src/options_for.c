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
#include "commande_struct.h"
#include "iterative_command.h"
#include "options_for.h"
 
AllOptions get_option(char *option)
{
    if (strcmp(option, "-r") == 0)
    {
        return r;
    }
    else if (strcmp(option, "-A") == 0)
    {
        return A;
    }
    else if (strcmp(option, "-e") == 0)
    {
        return e;
    }
    else if (strcmp(option, "-t") == 0)
    {
        return t;
    }
    else if (strcmp(option, "-p") == 0)
    {
        return p;
    } 
    else if (strcmp(option, "{") == 0)
    {
        return s_o;
    }
    else
    {
        return 1;
    }
}

int verif_option(char **arguments)
{
    int i = 4;
    while (get_option(arguments[i]) != 1)
    {
        i++;
    }
    return i+1;
}


int mon_A(char **arguments,size_t taille)
{
     int result = 1;
    int index = verif_arguments(arguments, taille);
    if (index == 1)
    {
        return 1;
    }
    size_t j = 0;
    char **tableau = recuperation_option(arguments, taille, &j, index);
    if (tableau == NULL)
    {
        perror("tableau NULL");
        return 1;
    }
    //    for (size_t k = 0; tableau[k] != NULL; k++)
    //             {
    //                 printf("tableau[%zu] = %s\n", k, tableau[k]);
    //             }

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
            // Vérifier si l'entrée est un répertoire

            char *dynamic_path = strdup(path);
            if (dynamic_path == NULL)
            {
                perror("Erreur d'allocation mémoire pour chemin\n");
                continue;
            }
            char first_char = '\0';
            // Traitement des arguments contenant $F
            // printf("%d\n",index);
            for (size_t i = index; i < taille - 1; i++)
            {
                char *arg = strdup(arguments[i]);
                char *pos;
                // Chercher un $ suivi de n'importe quel caractère
                while ((pos = strchr(arg, '$')) != NULL && *(pos + 1) != '\0')
                {
                    if (first_char == '\0')
                    {
                        first_char = *(pos + 1); // Stocker le premier caractère après $
                    }

                    if (*(pos + 1) == first_char)
                    {
                        char *new_arg = malloc(PATH_MAX);
                        if (new_arg == NULL)
                        {
                            perror("Erreur d'allocation mémoire");
                            free(arg);
                            continue;
                        }

                        // Copie la partie avant $
                        strncpy(new_arg, arg, pos - arg);
                        new_arg[pos - arg] = '\0';
                        // Ajoute le chemin
                        strcat(new_arg, dynamic_path);
                        // Ajoute le reste de l'argument après le caractère qui suit $
                        strcat(new_arg, pos + 2);
                        free(arg);
                        arg = new_arg;
                    }
                    else
                    {
                        break; // Ne pas remplacer si ce n'est pas le bon caractère
                    }
                }
                tableau[i - index] = strdup(arg);
                free(arg);
            }
            tableau[j + 1] = NULL;
            // for (size_t k = 0; tableau[k] != NULL; k++)
            // {
            //     printf("tableau[%zu] = %s\n", k, tableau[k]);
            // }

            //    printf("%zu\n",j);
            if (contains_pointVirgule(tableau, j + 1) && strcmp(tableau[0],"for")!=0 )
            {
                result = execute_sequence(tableau);
            }
            else
            {
                result = execute_command(tableau, j + 1);
            }
            if (result != 0)
            {
                perror("Erreur lors de l'exécution de la commande\n");
            }
            // Libération de la mémoire
            for (size_t i = 0; i < j; i++)
            {
                free(tableau[i]);
            }
            free(dynamic_path);
        }
    }
    free(tableau);
    closedir(dirp);
    return 0;
}

int sans_opt(char **arguments, size_t taille)
{
    int result = 1;
    int index = verif_arguments(arguments, taille);
    if (index == 1)
    {
        return 1;
    }
    size_t j = 0;
    char **tableau = recuperation_option(arguments, taille, &j, index);
    if (tableau == NULL)
    {
        perror("tableau NULL");
        return 1;
    }
    //    for (size_t k = 0; tableau[k] != NULL; k++)
    //             {
    //                 printf("tableau[%zu] = %s\n", k, tableau[k]);
    //             }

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
            entry->d_name[0] != '.')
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
            char first_char = '\0';
            // Traitement des arguments contenant $F
            // printf("%d\n",index);
            for (size_t i = index; i < taille - 1; i++)
            {
                char *arg = strdup(arguments[i]);
                char *pos;
                // Chercher un $ suivi de n'importe quel caractère
                while ((pos = strchr(arg, '$')) != NULL && *(pos + 1) != '\0')
                {
                    if (first_char == '\0')
                    {
                        first_char = *(pos + 1); // Stocker le premier caractère après $
                    }

                    if (*(pos + 1) == first_char)
                    {
                        char *new_arg = malloc(PATH_MAX);
                        if (new_arg == NULL)
                        {
                            perror("Erreur d'allocation mémoire");
                            free(arg);
                            continue;
                        }

                        // Copie la partie avant $
                        strncpy(new_arg, arg, pos - arg);
                        new_arg[pos - arg] = '\0';
                        // Ajoute le chemin
                        strcat(new_arg, dynamic_path);
                        // Ajoute le reste de l'argument après le caractère qui suit $
                        strcat(new_arg, pos + 2);
                        free(arg);
                        arg = new_arg;
                    }
                    else
                    {
                        break; // Ne pas remplacer si ce n'est pas le bon caractère
                    }
                }
                tableau[i - index] = strdup(arg);
                free(arg);
            }
            tableau[j + 1] = NULL;
            // for (size_t k = 0; tableau[k] != NULL; k++)
            // {
            //     printf("tableau[%zu] = %s\n", k, tableau[k]);
            // }

            //    printf("%zu\n",j);
            if (contains_pointVirgule(tableau, j + 1) && strcmp(tableau[0],"for")!=0 )
            {
                result = execute_sequence(tableau);
            }
            else
            {
                result = execute_command(tableau, j + 1);
            }
            if (result != 0)
            {
                perror("Erreur lors de l'exécution de la commande\n");
            }
            // Libération de la mémoire
            for (size_t i = 0; i < j; i++)
            {
                free(tableau[i]);
            }
            free(dynamic_path);
        }
    }
    free(tableau);
    closedir(dirp);
    return 0;
}

