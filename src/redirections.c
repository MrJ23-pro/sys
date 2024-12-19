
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
    int fd = -1;        // Descripteur de fichier
    int sortie = -1;    // STDOUT_FILENO ou STDERR_FILENO
    int flags = 0;      // Options d'ouverture
    int exl=0;          // Variable pour la gestion de O_EXCL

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
    fd = open(file, flags, 0664);  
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
