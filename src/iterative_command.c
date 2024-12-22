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
    if (taille < 6) // Vérifie qu'il y a assez d'arguments
    {
        perror("Erreur : pas assez d'arguments.\n");
        return 1;
    }

    // Vérifie la syntaxe de base : "for ... in { ... }"
    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[taille - 1], "}") != 0)
    {
        perror("Erreur : mauvaise syntaxe.\n");
        return 1;
    }

    // Vérifie que -p est suivi d'une valeur numérique valide
    for (size_t i = 3; i < taille; i++)
    {
        if (strcmp(arguments[i], "-p") == 0)
        {
            if (i + 1 >= taille || atoi(arguments[i + 1]) <= 0)
            {
                perror("Erreur : valeur incorrecte pour -p.\n");
                return 1;
            }
            i++; // Saute la valeur de -p
        }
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
        perror("Erreur : mauvaise syntaxe.\n");
        return 1;
    }

    return index; // Retourne l'index où les éléments commencent
}

// Fonction principale de la boucle for
int my_for(char **arguments, size_t taille)
{
    int max_processes = 1; // Par défaut, aucune parallélisation
    size_t cmd_start = 0;

    // Analyse des arguments pour trouver -p et les autres options
    for (size_t i = 3; i < taille - 1; i++)
    {
        if (strcmp(arguments[i], "{") == 0)
        {
            cmd_start = i + 1; // Début de la commande à exécuter
            break;
        }
        if (strcmp(arguments[i], "-p") == 0 && i + 1 < taille - 1)
        {
            max_processes = atoi(arguments[++i]);
        }
    }

    if (cmd_start == 0)
    {
        perror("Syntaxe incorrecte : manque les accolades\n");
        return 1;
    }

    size_t num_items = cmd_start - 3; // Nombre d'éléments dans la liste "in"
    pid_t *processes = malloc(max_processes * sizeof(pid_t)); // Tableau dynamique pour les processus
    size_t active_processes = 0;

    // Parcours des éléments dans la liste
    for (size_t i = 3; i < cmd_start - 1; i++)
    {
        pid_t pid = fork();

        if (pid == 0)
        {
            // Processus fils : exécute la commande
            char *cmd[1024];
            size_t k = 0;
            for (size_t j = cmd_start; j < taille - 1; j++)
            {
                if (strcmp(arguments[j], "$F") == 0)
                {
                    cmd[k++] = arguments[i];
                }
                else
                {
                    cmd[k++] = arguments[j];
                }
            }
            cmd[k] = NULL;

            execvp(cmd[0], cmd); // Exécute la commande
            perror("Erreur d'exécution de la commande\n");
            exit(1);
        }
        else if (pid > 0)
        {
            // Processus parent : garde la trace du processus
            processes[active_processes++] = pid;

            // Si le nombre de processus atteint la limite, attendre
            if (active_processes >= max_processes)
            {
                waitpid(processes[0], NULL, 0);
                memmove(processes, processes + 1, (active_processes - 1) * sizeof(pid_t));
                active_processes--;
            }
        }
        else
        {
            perror("Erreur de fork\n");
            free(processes);
            return 1;
        }
    }

    // Attendre les processus restants
    for (size_t i = 0; i < active_processes; i++)
    {
        waitpid(processes[i], NULL, 0);
    }

    free(processes);
    return 0;
}
