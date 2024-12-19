#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include "redirection.h"
#include <errno.h>


// Fonction qui gère toutes les redirections
int all_redirection(char *symb, char *file)
{ 
    // Initialisation des variables
    int fd;
    int flags;
    int sortie;

    // Gestion des redirections
    switch (symb[0])
    {
        case '<':
            fd = open(file, O_RDONLY); // Ouvre le fichier en lecture seule
            sortie = STDIN_FILENO;
            break;
        case '>':
            if (symb[1] == '>')
            {
                flags = O_CREAT | O_WRONLY | O_APPEND; // Crée le fichier s'il n'existe pas, écrit dedans et ajoute à la fin
                sortie = STDOUT_FILENO;
            }
            else
            {
                flags = O_CREAT | O_WRONLY | O_EXCL; // Crée le fichier s'il n'existe pas, écrit dedans et écrase le contenu
                sortie = STDOUT_FILENO;
            }

            fd = open(file, flags, 0644); // Ouvre le fichier avec les flags et les permissions
            if (fd < 0 && errno == EEXIST) // Si le fichier existe déjà
            {
                perror("open");
                return 1;
            }
            break; 
            // Gestion des redirections d'erreur
        case '2':
            if (symb[1] == '>') // Si le symbole est '2>'
            {
                if (symb[2] == '>') //Si le sumbole est 2>>
                {
                    flags = O_CREAT | O_WRONLY | O_APPEND; // Crée le fichier s'il n'existe pas, écrit dedans et ajoute à la fin
                }
                else
                {
                    flags = O_CREAT | O_WRONLY | O_TRUNC; // Crée le fichier s'il n'existe pas, écrit dedans et écrase le contenu
                }
                sortie = STDERR_FILENO;
                fd = open(file, flags, 0644);
            }
            else
            {
               perror("Redirection");
                return 1;
            }
            break;
        default:
           perror("Redirection");
            return 1;
    }
 // Gestion des erreurs
    if (fd < 0)
    {
        perror("open");
        return 1;
    }

// Redirection de la sortie standard
    if (dup2(fd, sortie) < 0) 
    {
        perror("dup2");
        close(fd);
        return 1;
    }

    close(fd);
    return 0;
}