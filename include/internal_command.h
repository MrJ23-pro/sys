#include <stdio.h>


#ifndef INTERNAL_COMMAND_H
#define INTERNAL_COMMAND_H

int mon_pwd(size_t taille);
int exit_shell(int result, char **arguments,size_t taille);
int ftype(char **ref, size_t taille);
int mon_cd(char **arguments,size_t taille);

#endif
