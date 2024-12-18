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
#include "ifcommande.h"

#include <stdbool.h>

typedef struct
{
    bool opt_A;  // Option -A (inclure fichiers cachés)
    bool opt_r;  // Option -r (récursif)
    char *opt_e; // Option -e (extension)
    char opt_t;  // Option -t (type de fichier)
    int opt_p;   // Option -p (parallèle)
} ForOptions;

// Vérifie si les arguments sont corrects et détermine l'index
int verif_arguments(char **arguments, size_t taille)
{
    if (taille < 8) // Vérifie qu'il y a assez d'arguments
    {
        fprintf(stderr, "Erreur : nombre d'arguments insuffisant.\n");
        return 1;
    }

    // Vérifie la syntaxe de base : "for ... in { ... }"
    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[taille - 1], "}") != 0)
    {
        fprintf(stderr, "Erreur : syntaxe invalide.\n");
        return 1;
    }

    // Recherche de l'index où '{' apparaît
    size_t index = 0;
    for (size_t i = 3; i < taille; i++)
    {
        if (strcmp(arguments[i], "{") == 0)
        {
            index = i + 1; // Position après '{'
            break;
        }
    }

    // Si '{' n'a pas été trouvé
    if (index == 0 || index >= taille - 1)
    {
        fprintf(stderr, "Erreur : '{' manquant ou mal placé.\n");
        return 1;
    }

    return index; // Retourne l'index où les éléments commencent
}

// Récupère les options de la commande
char **recuperation_option(char **arguments, size_t taille, size_t *index, int indexArgument)
{
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *)); // Allocation mémoire pour le tableau
    if (tableau == NULL)                                   // Erreur d'allocation mémoire
    {
        perror("tableau NULL");
        return NULL;
    }

    tableau[0] = arguments[indexArgument]; // On récupère la commande
    size_t j = 1;
    int k = indexArgument + 1;
    for (size_t i = k; i < taille - 2; i++) // On récupère les options
    {
        tableau[j++] = arguments[i];
    }
    *index = j; // On met à jour l'index
    // for (size_t i = 0; i < j; i++)
    // {
    //     printf("tableau[%zu] = %s\n", i, tableau[i]);
    // }
    return tableau; // On retourne le tableau
}

int process_directory_entry(char **arguments, size_t taille, size_t index, char *dynamic_path, char **tableau, size_t j)
{
    char first_char = '\0';

    for (size_t i = index; i < taille - 1; i++)
    {
        char *arg = strdup(arguments[i]);

        if (arg == NULL)
        {
            perror("Erreur d'allocation mémoire");
            return 1; // Gérer l'échec d'allocation
        }

        char *pos;
        while ((pos = strchr(arg, '$')) != NULL && *(pos + 1) != '\0')
        {
            if (first_char == '\0')
            {
                first_char = *(pos + 1);
            }

            if (*(pos + 1) == first_char)
            {
                char *new_arg = malloc(PATH_MAX);
                if (new_arg == NULL)
                {
                    perror("Erreur d'allocation mémoire");
                    free(arg);
                    return 1;
                }

                strncpy(new_arg, arg, pos - arg);
                new_arg[pos - arg] = '\0';
                strcat(new_arg, dynamic_path);
                strcat(new_arg, pos + 2);
                free(arg);     // Libérer l'ancien arg
                arg = new_arg; // Mettre à jour arg avec le nouveau
            }
            else
            {
                break; // Sortir de la boucle si les caractères ne correspondent pas
            }
        }

        tableau[i - index] = arg; // pas besoin de strdup ici si arg est déjà dupliqué
    }

    tableau[j + 1] = NULL;

    int result;
    IfCommand if_cmd;

    if (parse_if_command(tableau, j + 1, &if_cmd))
    {
        result = execute_if_command(&if_cmd);
        free_if_command(&if_cmd); // Libérer les ressources de if_cmd
    }
    else if (contains_pointVirgule(tableau, j + 1) && strcmp(tableau[0], "for") != 0)
    {
        result = execute_sequence(tableau);
    }
    else
    {
        result = execute_command(tableau, j + 1);
    }

    // Libérer la mémoire des arguments dans tableau

    for (size_t i = 0; i < j + 1; i++)
    {
        free(tableau[i]);
    }

    return result; // Retourner le résultat de l'exécution
}

int iterate_directory(char **arguments, size_t taille, size_t index,
                      char **tableau, size_t j, ForOptions *options, char *current_dir)
{

    DIR *dirp = opendir(current_dir ? current_dir : arguments[3]);

    if (dirp == NULL)
    {
        perror("Erreur lors de l'ouverture du répertoire");
        return 1;
    }

    struct dirent *entry;
    char path[PATH_MAX];
    int result = 0;
    int max_return_value = 0;

    while ((entry = readdir(dirp)) != NULL)
    {
        // Vérification du nom (. et ..)
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        // Gestion de l'option -A (fichiers cachés)
        if (!options->opt_A && entry->d_name[0] == '.')
            continue;

        // Ensuite, vérifiez le type de fichier

        // Construction du chemin complet
        if (snprintf(path, sizeof(path), "%s/%s",
                     current_dir ? current_dir : arguments[3], entry->d_name) >= PATH_MAX)
        {
            perror("Chemin trop long");
            continue;
        }
        char *dynamic_path = strdup(path);
        if (!dynamic_path)
        {
            perror("Erreur d'allocation mémoire");
            continue;
        }

        struct stat st;
        if (lstat(dynamic_path, &st) == -1)
        {
            free(dynamic_path);
            continue;
        }

        if (S_ISDIR(st.st_mode) && options->opt_r)
        {
            result = iterate_directory(arguments, taille, index, tableau, j, options, dynamic_path);
            if (result > max_return_value) // Mettre à jour le maximum
                max_return_value = result;
            if (result != 0)
            {
                free(dynamic_path);
                break;
            }
        }
        if (options->opt_t)
        {
            // if(options->opt_t == 'd'){
            //     printf("je suis dans directory \n");
            // }

            // print otpions
            //   printf("options->opt_t : %c\n", options->opt_t);
            if ((options->opt_t == 'f' && entry->d_type != DT_REG) ||
                (options->opt_t == 'd' && entry->d_type != DT_DIR) ||
                (options->opt_t == 'l' && entry->d_type != DT_LNK) ||
                (options->opt_t == 'p' && entry->d_type != DT_FIFO))
            {
                // printf("type de fichier : %d\n", entry->d_type);
                free(dynamic_path);
                continue;
            }
        }

        if (options->opt_e)
        {
            int len = strlen(options->opt_e);
            char *dot = strrchr(entry->d_name, '.');
            if (!dot || strcmp(dot + 1, options->opt_e) != 0)
            {
                free(dynamic_path);
                continue;
            }

            // Tronquer l'extension pour la variable F

            int len_dot = strlen(dot);
            int newlen = strlen(path) - len_dot;

            // Allouer de la mémoire pour la nouvelle chaîne tronquée
            char *new_dynamic_path = malloc(newlen + 1);
            if (!new_dynamic_path)
            {
                perror("Erreur d'allocation mémoire");

                free(dynamic_path);
                continue;
            }

            // Copier la partie de la chaîne sans l'extension
            strncpy(new_dynamic_path, dynamic_path, newlen);
            new_dynamic_path[newlen] = '\0'; // Ajouter le caractère nul de fin

            free(dynamic_path);              // Libérer l'ancienne mémoire
            dynamic_path = new_dynamic_path; // Mettre à jour le pointeur

            if (!dynamic_path)
            {
                perror("Erreur d'allocation mémoire");
                continue;
            }
        }

        // Traitement du fichier courant
        result = process_directory_entry(arguments, taille, index,
                                         dynamic_path, tableau, j);
        free(dynamic_path);
        if (result > max_return_value) // Mettre à jour le maximum
            max_return_value = result;
    }

    closedir(dirp);
    return max_return_value;
}

// Fonction qui exécute la commande for
int my_for(char **arguments, size_t taille)
{

    ForOptions options = {false, false, NULL, 0, 0};

    int index = verif_arguments(arguments, taille);
    if (index == 1)
    {
        return 1;
    }

    for (size_t i = 4; i < taille - 1; i++)
    {
        if (strcmp(arguments[i], "{") == 0)
        {
            // Arrêtez l'analyse des options à l'apparition de `{`
            break;
        }
        if (strcmp(arguments[i], "-A") == 0)
        {
            options.opt_A = true;
        }
        else if (strcmp(arguments[i], "-r") == 0)
        {
            options.opt_r = true;
        }
        else if (strcmp(arguments[i], "-e") == 0 && i + 1 < taille - 1)
        {
            options.opt_e = arguments[++i];
        }
        else if (strcmp(arguments[i], "-t") == 0 && i + 1 < taille - 1)
        {
            options.opt_t = arguments[++i][0];
        }
        else if (strcmp(arguments[i], "-p") == 0 && i + 1 < taille - 1)
        {
            options.opt_p = atoi(arguments[++i]);
        }
        else
        {
            fprintf(stderr, "Option inconnue ou mal placée : %s\n", arguments[i]);
            return 1;
        }
    }

    size_t j = 0;
    char **tableau = recuperation_option(arguments, taille, &j, index);
    if (tableau == NULL)
    {
        perror("tableau NULL");
        return 1;
    }

    int result = iterate_directory(arguments, taille, index, tableau, j, &options, NULL);

    free(tableau);
    return result;
}
