
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include "redirection.h"
#include <errno.h>
#include "internal_command.h"



// Fonction qui gère toutes les redirections
int all_redirection(char *symb, char *file)
{
    int fd = -1;        // Descripteur de fichier
    int sortie = -1;    // STDOUT_FILENO ou STDERR_FILENO
    int flags = 0;      // Options d'ouverture
    int exl=0;

    if (strcmp(symb, ">") == 0) {
        // Redirection de la sortie standard (écrase le fichier)
        sortie = STDOUT_FILENO;
        flags = O_CREAT | O_WRONLY | O_EXCL;
        exl=1;
        
        
    } 
    else if (strcmp(symb, ">>") == 0) {
        // Redirection de la sortie standard (ajoute au fichier)
        sortie = STDOUT_FILENO;
        flags = O_CREAT | O_WRONLY | O_APPEND;
    } 
    else if (strcmp(symb, ">|") == 0) {
        // Redirection de la sortie standard (écrase le fichier, même si noclobber est activé)
        sortie = STDOUT_FILENO;
        flags = O_CREAT | O_WRONLY | O_TRUNC;
    }
    else if (strcmp(symb, "2>") == 0) {
        // Redirection des erreurs (écrase le fichier)
        sortie = STDERR_FILENO;
        flags = O_CREAT | O_WRONLY | O_EXCL;
        exl=1;
    } 
    else if (strcmp(symb, "2>>") == 0) {
        // Redirection des erreurs (ajoute au fichier)
        sortie = STDERR_FILENO;
        flags = O_CREAT | O_WRONLY | O_APPEND;
    } 
    else if (strcmp(symb, "2>|") == 0) {
        // Redirection des erreurs (écrase le fichier, même si noclobber est activé)
        sortie = STDERR_FILENO;
        flags = O_CREAT | O_WRONLY | O_TRUNC;
    }
    else if (strcmp(symb, "<") == 0) {
        // Redirection d'entrée (lecture d'un fichier)
        sortie = STDIN_FILENO;
        flags = O_RDONLY;
    } 
    else {
        perror("all_redirection");
        return 1;
    }

    // Ouverture du fichier avec les flags appropriés
    fd = open(file, flags, 0644);  // Changé les permissions à 0644
    if (fd < 0) {
        if (exl == 1 && errno == EEXIST) {
            perror("pipeline_run");
            return 1;
        }
    perror("open");
    return 1;
    }

// Redirection vers le descripteur souhaité
if (dup2(fd, sortie) < 0) {
    perror("dup2");
    close(fd);
    return 1;
}

close(fd);
return 0;
}


int redirections(char **arguments, size_t taille) {
    if (taille <= 0 || arguments == NULL) {
        return 1;
    }

    for (size_t i = 0; i < taille; i++) {
        // Vérifie si l'argument courant est un symbole de redirection
        if (arguments[i] != NULL && 
           (strcmp(arguments[i], "<") == 0 || strcmp(arguments[i], ">") == 0 || 
            strcmp(arguments[i], ">>") == 0 || strcmp(arguments[i], "2>") == 0 || 
            strcmp(arguments[i], "2>>") == 0 || strcmp(arguments[i], ">|") == 0 || 
            strcmp(arguments[i], "2>|") == 0)) {
            
            // Vérifie si c'est une commande exit avec redirection
            if (i > 0 && strcmp(arguments[i-1], "exit") == 0) {
                free(arguments);
                exit_shell(EXIT_SUCCESS, NULL, 0);
            }

            // Vérifie s'il y a un fichier après le symbole de redirection
            if (i + 1 >= taille || arguments[i + 1] == NULL) {
                fprintf(stderr, "Erreur: fichier manquant pour la redirection\n");
                return 1;
            }

            // Applique la redirection
            int ret = all_redirection(arguments[i], arguments[i + 1]);
            if (ret != 0) {
                return ret;
            }

            // Supprime le symbole de redirection et le nom du fichier des arguments
            for (size_t j = i; j < taille - 2; j++) {
                arguments[j] = arguments[j + 2];
            }
            taille -= 2;
            i--; // Pour ne pas sauter le prochain argument après décalage
        }
    }

    return 0;
}
