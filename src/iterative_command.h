#include <stdio.h>


#ifndef ITERATIVE_COMMAND_H
#define ITERATIVE_COMMAND_H

<<<<<<< HEAD
int se_termine_par(const char *str, const char *suffixe);
int verif_arguments(char **arguments, size_t taille); //verifie si les arguments sont corrects
char **recuperation_option(char **arguments, size_t taille,int *index );
int execute_command_for_file(char **arguments, size_t taille, const char *fichier);
int traiter_repertoire_recursivement(char **arguments, size_t taille, const char *repertoire, int inclure_fichiers_caches, int recursive, char *filtre_extension);
=======

int verif_arguments(char **arguments, size_t taille); //verifie si les arguments sont corrects
char **recuperation_option(char **arguments, size_t taille,int *index );
>>>>>>> origin/develop
int my_for(char **arguments, size_t taille); //fonction qui execute la commande for


#endif
