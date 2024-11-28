#include <stdio.h>


#ifndef INTERNAL_COMMAND_H
#define INTERNAL_COMMAND_H

int mon_pwd();
void exit_shell(int result,char **arguments);
int ftype(char **ref,size_t taille);
int mon_cd(char **arguments);

#endif
