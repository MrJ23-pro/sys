#include <stdio.h>


#ifndef OPTIONS_FOR_H
#define OPTIONS_FOR_H


typedef enum
{
    r,
    A,
    e,
    t,
    p,
    s_o,

} AllOptions;

AllOptions get_option(char *option);
int verif_option(char **arguments);

int mon_A(char **arguments,size_t taille);
int sans_opt(char **arguments,size_t taille);




#endif
