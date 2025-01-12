#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <limits.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>
#include "external_command.h"
#include "internal_command.h"
#include "shell.h"
#include "commande_struct.h"
#include "ifcommande.h"
#include "iterative_command.h"
#include "pipelines.h"
#include <stdbool.h>

// Vérifie si les arguments sont corrects et détermine l'index
int verif_arguments(char **arguments, size_t taille)
{
    if (taille < 6) // Vérifie qu'il y a assez d'arguments
    {
        perror("Erreur : pas assez d'arguments.");
        return -1;
    }

    // Vérifie la syntaxe de base : "for ... in { ... }"
    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[taille - 1], "}") != 0)
    {
        perror("Erreur : mauvaise syntaxe.");
        return -1;
    }

    // Recherche de l'index où '{' apparaît
    for (size_t i = 3; i < taille; i++)
    {
        if (strcmp(arguments[i], "{") == 0)
        {
            return i + 1; // Position après '{'
        }
    }

    perror("Erreur : mauvaise syntaxe, accolades manquantes.");
    return -1;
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

// Fonction pour traiter une entrée de répertoire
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

        tableau[i - index] = arg;
    }

    tableau[j + 1] = NULL;

    int result;

    result = execute_command(tableau, j + 1);

    // Libérer la mémoire des arguments dans tableau

    for (size_t i = 0; i < j + 1; i++)
    {
        free(tableau[i]);
    }

    return result; // Retourner le résultat de l'exécution
}

// Fonction pour itérer sur les entrées du répertoire
int iterate_directory(char **arguments, size_t taille, size_t index, char **tableau, size_t j, ForOptions *options, char *current_dir)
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

int my_for(char **arguments, size_t taille)
{
    int max_processus = 1;
    int debut_commande = verif_arguments(arguments, taille);

    if (debut_commande == -1)
        return 1; // Erreur de syntaxe détectée

    // Analyse des arguments pour détecter -p et déterminer les commandes
    for (size_t i = 3; i < debut_commande - 1; i++)
    {
        if (strcmp(arguments[i], "-p") == 0 && i + 1 < debut_commande - 1)
        {
            max_processus = atoi(arguments[++i]);
            if (max_processus <= 0)
            {
                perror("Erreur : valeur invalide pour -p\n");
                return 1;
            }
        }
    }

    // Lecture des fichiers dans le répertoire spécifié
    DIR *dir = opendir(arguments[3]);
    if (!dir)
    {
        perror("Erreur : impossible d'ouvrir le répertoire spécifié");
        return 1;
    }

    struct dirent *entry;
    char **fichiers = malloc(1024 * sizeof(char *));
    size_t nombre_fichiers = 0;

    while ((entry = readdir(dir)) != NULL)
    {
        // Ignorer "." et ".."
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        fichiers[nombre_fichiers] = malloc(PATH_MAX);
        snprintf(fichiers[nombre_fichiers], PATH_MAX, "%s/%s", arguments[3], entry->d_name);
        nombre_fichiers++;
    }

    closedir(dir);

    pid_t *processus = malloc(max_processus * sizeof(pid_t));
    size_t processus_actifs = 0;

    for (size_t i = 0; i < nombre_fichiers; i++)
    {
        if (processus_actifs >= max_processus)
        {
            waitpid(processus[0], NULL, 0);
            memmove(processus, processus + 1, (processus_actifs - 1) * sizeof(pid_t));
            processus_actifs--;
        }

        pid_t pid = fork();

        if (pid == 0)
        {
            char buffer[4096] = "";

            for (size_t j = debut_commande; j < taille - 1; j++)
            {
                if (strcmp(arguments[j], "$F") == 0)
                {
                    strncat(buffer, fichiers[i], sizeof(buffer) - strlen(buffer) - 1);
                }
                else
                {
                    strncat(buffer, arguments[j], sizeof(buffer) - strlen(buffer) - 1);
                }
                strncat(buffer, " ", sizeof(buffer) - strlen(buffer) - 1);
            }

            printf("Traitement : %s\n", fichiers[i]);

            execlp("sh", "sh", "-c", buffer, NULL);
            perror("Erreur lors de l'exécution de la commande\n");
            exit(1);
        }
        else if (pid > 0)
        {
            processus[processus_actifs++] = pid;
        }
        else
        {
            perror("Erreur de fork\n");
            free(processus);
            for (size_t k = 0; k < nombre_fichiers; k++)
                free(fichiers[k]);
            free(fichiers);
            return 1;
        }
    }

    while (processus_actifs > 0)
    {
        waitpid(processus[--processus_actifs], NULL, 0);
    }

    free(processus);
    for (size_t i = 0; i < nombre_fichiers; i++)
        free(fichiers[i]);
    free(fichiers);
    return 0;
}
//essai