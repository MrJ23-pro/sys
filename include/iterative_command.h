#include <stdio.h>


#ifndef ITERATIVE_COMMAND_H
#define ITERATIVE_COMMAND_H


int verif_arguments(char **arguments, size_t taille);
char **recuperation_option(char **arguments, size_t taille,int *index );
int my_for(char **arguments, size_t taille);

#endif
