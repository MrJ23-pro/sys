#include <stdio.h>


#ifndef INTERNAL_COMMAND_H
#define INTERNAL_COMMAND_H

int mon_pwd(); // affiche le chemin du répertoire courant
void exit_shell(int result,char **arguments); // quitte le shell
int ftype(char **ref,size_t taille); // affiche le type d'un fichier
int mon_cd(char **arguments,size_t taille);  // change le répertoire courant

#endif
