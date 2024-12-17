#include <stdio.h>


#ifndef ITERATIVE_COMMAND_H
#define ITERATIVE_COMMAND_H

int verif_arguments(char **arguments, size_t taille); //verifie si les arguments sont corrects
char **recuperation_option(char **arguments, size_t taille, size_t *index, int indexArgument);
int my_for(char **arguments, size_t taille); //fonction qui execute la commande for


#endif
