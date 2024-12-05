#ifndef REDIRECTION_H
#define REDIRECTION_H

typedef struct {
    char *input_file;    // Fichier entrée standard
    char *output_file;   // Fichier sortie standard
    char *error_file;    // Fichier sortie erreur
    int append_output;   // 1 si ajout sortie standard
    int overwrite_output; // 1 si écrasement sortie standard
    int append_error;    // 1 si ajout sortie erreur
    int overwrite_error; // 1 si écrasement sortie erreur
} Redirection;

int apply_redirection(Redirection *redir);


#endif
