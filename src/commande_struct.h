#ifndef COMMANDE_STRUCT_H
#define COMMANDE_STRUCT_H

#define BUFFER_SIZE 1024

// Structure pour stocker une commande avec ses redirections
typedef struct {
    char *args[BUFFER_SIZE];     // Arguments de la commande
    char *stdin_file;            // Fichier d'entrée (<)
    char *stdout_file;           // Fichier de sortie (>)
    char *stderr_file;           // Fichier d'erreur (2>)
} commande;

#endif /* COMMANDE_STRUCT_H */
