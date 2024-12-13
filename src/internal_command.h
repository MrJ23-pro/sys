#include <stdio.h>


#ifndef INTERNAL_COMMAND_H
#define INTERNAL_COMMAND_H

int mon_pwd(size_t taille); // affiche le chemin du répertoire courant
int exit_shell(int result,char **arguments,size_t taille); // quitte le shell
int ftype(char **ref,size_t taille); // affiche le type d'un fichier
int mon_cd(char **arguments,size_t taille);  // change le répertoire courant

#endif
