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
#include "iterative_command.h"
#include "pipelines.h"

#include <stdbool.h>

// Vérifie si les arguments sont corrects et détermine l'index
int verif_arguments(char **arguments, size_t taille)
{
    if (taille < 5) // Minimum requis : "for var in dir {"
    {
        perror("Erreur : pas assez d'arguments.\n");
        return 1;
    }

    // Vérifie la syntaxe de base : "for ... in"
    if (strcmp(arguments[2], "in") != 0)
    {
        perror("Erreur : mauvaise syntaxe.\n");
        return 1;
    }

    // Vérifie la présence de "}" à la fin
    if (strcmp(arguments[taille - 1], "}") != 0)
    {
        perror("Erreur : mauvaise syntaxe.\n");
        return 1;
    }

    // Recherche de l'index où '{' apparaît
    size_t index = 0;
    for (size_t i = 4; i < taille; i++) // Commence après "for var in dir"
    {
        if (strcmp(arguments[i], "{") == 0)
        {
            index = i + 1; // Position après '{'
            break;
        }
    }

    // Si '{' n'a pas été trouvé ou s'il est à la fin
    if (index == 0 || index >= taille - 1)
    {
        perror("Erreur : mauvaise syntaxe.\n");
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
    *index = j;     // On met à jour l'index
    return tableau; // On retourne le tableau
}

/*
    Fonction pour exécuter la commande for
    -> Vérifie si les arguments sont corrects
    -> Récupère les options
    -> Ouvre le répertoire
    -> Itère sur les entrées du répertoire
    -> Exécute les commandes
*/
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
        // Remplacer les variables par le chemin dynamique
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

        if (strcmp(arg, "$f") == 0)
        {
            tableau[i - index] = dynamic_path;
        }
        else
        {
            tableau[i - index] = arg;
        }
    }

    tableau[j + 1] = NULL;

    int result;

    result = execute_command(tableau, j + 1);

    // Si SIGINT a été reçu, on arrête immédiatement
    extern volatile sig_atomic_t sigint_structured;
    if (sigint_structured) {
        return result;
    }

    // Libérer la mémoire des arguments dans tableau

    for (size_t i = 0; i < j + 1; i++)
    {
        free(tableau[i]);
    }

    return result; // Retourner le résultat de l'exécution
}

/*
    Fonction pour itérer sur les entrées du répertoire
    -> Ouvre le répertoire
    -> Vérifie le nom du fichier
    -> Vérifie le type de fichier
    -> Construit le chemin complet
    -> Vérifie les options
    -> Traite le fichier courant
    -> Met à jour le maximum
*/
int iterate_directory(char **arguments, size_t taille, size_t index, char **tableau, size_t j, ForOptions *options, char *current_dir)
{
    DIR *dirp = opendir(current_dir ? current_dir : arguments[3]);
    if (dirp == NULL)
    {
        perror("Erreur lors de l'ouverture du répertoire");
        return 1;
    }

    int active_processes = 0;
    int max_return_value = 0;

    // Mode parallèle
    if (options->opt_p > 0) {
        int file_count = 0;
        struct dirent *entry;

        // Compter le nombre de fichiers dans le répertoire
        while ((entry = readdir(dirp)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;
            if (!options->opt_A && entry->d_name[0] == '.')
                continue;
            file_count++;
        }

        // Revenir au début du répertoire
        rewinddir(dirp);

        // Traiter chaque fichier en parallèle
        while ((entry = readdir(dirp)) != NULL) {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;
            if (!options->opt_A && entry->d_name[0] == '.')
                continue;

            // Attendre si on a atteint le maximum de processus parallèles
            while (active_processes >= options->opt_p) {
                int status;
                wait(&status);
                active_processes--;
                if (WIFEXITED(status)) {
                    int exit_status = WEXITSTATUS(status);
                    if (exit_status > max_return_value)
                        max_return_value = exit_status;
                }
            }

            pid_t pid = fork();
            if (pid == 0) {
                // Processus fils
                char path[PATH_MAX];
                snprintf(path, sizeof(path), "%s/%s", 
                        current_dir ? current_dir : arguments[3], 
                        entry->d_name);
                char *dynamic_path = strdup(path);
                if (!dynamic_path) {
                    perror("Erreur d'allocation mémoire");
                    exit(1);
                }

                int result = process_directory_entry(arguments, taille, index, dynamic_path, tableau, j);
                free(dynamic_path);
                exit(result);
            } else if (pid > 0) {
                active_processes++;
            } else {
                perror("Erreur lors du fork");
            }
        }

        // Attendre tous les processus fils restants
        while (active_processes > 0) {
            int status;
            wait(&status);
            active_processes--;
            if (WIFEXITED(status)) {
                int exit_status = WEXITSTATUS(status);
                if (exit_status > max_return_value)
                    max_return_value = exit_status;
            }
        }
    } else {
        // Mode séquentiel (code existant)
        int result = 0;  // Déclaration de la variable result
        struct dirent *entry;
        while ((entry = readdir(dirp)) != NULL) {
            // Vérification du nom (. et ..)
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;

            // Gestion de l'option -A (fichiers cachés)
            if (!options->opt_A && entry->d_name[0] == '.')
                continue;

            // Construction du chemin complet
            char path[PATH_MAX];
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

            // Option r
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
            // option R
            if (options->opt_t)
            {

                if ((options->opt_t == 'f' && entry->d_type != DT_REG) ||
                    (options->opt_t == 'd' && entry->d_type != DT_DIR) ||
                    (options->opt_t == 'l' && entry->d_type != DT_LNK) ||
                    (options->opt_t == 'p' && entry->d_type != DT_FIFO))
                {

                    free(dynamic_path);
                    continue;
                }
            }

            // option e
            if (options->opt_e)
            {
                int len = strlen(options->opt_e);
                char *dot = strrchr(entry->d_name, '.');
                if (!dot || strcmp(dot + 1, options->opt_e) != 0)
                {
                    free(dynamic_path);
                    continue;
                }
                int len_dot = strlen(dot);
                int newlen = strlen(path) - len_dot;

                // Allocation de la mémoire pour la nouvelle chaîne tronquée
                char *new_dynamic_path = malloc(newlen + 1);
                if (!new_dynamic_path)
                {
                    perror("Erreur d'allocation mémoire");

                    free(dynamic_path);
                    continue;
                }

                // Copie la partie de la chaîne sans l'extension
                strncpy(new_dynamic_path, dynamic_path, newlen);
                new_dynamic_path[newlen] = '\0'; // Ajoute le caractère nul de fin

                free(dynamic_path);              // Libére l'ancienne mémoire
                dynamic_path = new_dynamic_path; // Mis à jour du pointeur

                if (!dynamic_path)
                {
                    perror("Erreur d'allocation mémoire");
                    continue;
                }
            }

            // Traitement du fichier courant
            int result = process_directory_entry(arguments, taille, index, dynamic_path, tableau, j);
            if (result > max_return_value)
                max_return_value = result;
            free(dynamic_path);

            // Si SIGINT a été reçu, on arrête la boucle
            extern volatile sig_atomic_t sigint_structured;
            if (sigint_structured) {
                closedir(dirp);
                return max_return_value;
            }
        }
    }

    closedir(dirp);
    return max_return_value;
}

/*
    Fonction pour exécuter la commande for
    -> Vérifie les arguments
    -> Récupère les options
    -> Récupère les arguments
    -> Itère sur le répertoire
    -> Libère la mémoire
*/
int my_for(char **arguments, size_t taille)
{
    // Initialisation des options
    ForOptions options = {false, false, NULL, 0, 0};

    // Parser les options après le nom du répertoire
    size_t i;
    for (i = 4; i < taille - 1; i++)
    {
        if (strcmp(arguments[i], "{") == 0)
        {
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
        // Ne pas considérer comme une erreur si ce n'est pas une option
        // (c'est probablement le nom du répertoire)
    }

    // Vérification des arguments après le parsing des options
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

    int result = iterate_directory(arguments, taille, index, tableau, j, &options, NULL);

    free(tableau);
    return result;
}
