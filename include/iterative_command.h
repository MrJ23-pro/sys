#include <stdio.h>
#include <stdbool.h>


#ifndef ITERATIVE_COMMAND_H
#define ITERATIVE_COMMAND_H


typedef struct
{
    bool opt_A;  // Option -A (inclure fichiers cachés)
    bool opt_r;  // Option -r (récursif)
    char *opt_e; // Option -e (extension)
    char opt_t;  // Option -t (type de fichier)
    int opt_p;   // Option -p (parallèle)
} ForOptions;

int verif_arguments(char **arguments, size_t taille); //verifie si les arguments sont corrects
char **recuperation_option(char **arguments, size_t taille, size_t *index, int indexArgument); //recupere les options de la commande
int iterate_directory(char **arguments, size_t taille, size_t index,char **tableau, size_t j, ForOptions *options, char *current_dir); //itere sur le repertoire
int process_directory_entry(char **arguments, size_t taille, size_t index, char *dynamic_path, char **tableau, size_t j); //traite le fichier courant
int my_for(char **arguments, size_t taille); //fonction qui execute la commande for




#endif
