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
#include <glob.h>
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

    // Expansion des fichiers avec glob()
    glob_t globbuf;
    memset(&globbuf, 0, sizeof(glob_t));

    // Vérifie si le motif contient des wildcards, sinon ajoute '/*'
    char pattern[PATH_MAX];
    if (strchr(arguments[3], '*') == NULL)
    {
        snprintf(pattern, sizeof(pattern), "%s/*", arguments[3]);
    }
    else
    {
        strncpy(pattern, arguments[3], sizeof(pattern) - 1);
        pattern[sizeof(pattern) - 1] = '\0';
    }

    if (glob(pattern, 0, NULL, &globbuf) != 0)
    {
        fprintf(stderr, "Erreur : aucun fichier trouvé pour %s\n", pattern);
        return 1;
    }

    size_t nombre_fichiers = globbuf.gl_pathc;
    char **fichiers = globbuf.gl_pathv;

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
            perror("Erreur d'exécution de la commande\n");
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
            globfree(&globbuf);
            return 1;
        }
    }

    while (processus_actifs > 0)
    {
        waitpid(processus[--processus_actifs], NULL, 0);
    }

    free(processus);
    globfree(&globbuf);
    return 0;
}
// Fonctionne par exemple avec cette ligne de commande : for F in test/* -p 2 { echo "Trait: $F"; sleep 2; } en ayant créer un dossier avec 3 fichiers file1.txt, file2.txt et file3.txt 
// Problmes avec autres lignes de commandes à revoir


// Autre méthode : gérer -p telle qu'une simple option au lieu de la traiter dans son ensemble