#include <stdio.h>


#ifndef INTERNAL_COMMAND_H
#define INTERNAL_COMMAND_H

int mon_pwd(size_t taille); // Fonction qui permet d'afficher le contenu du répertoire courant
int exit_shell(int result, char **arguments,size_t taille); // Fonction qui permet de quitter le shell
int ftype(char **ref, size_t taille); // Fonction qui permet d'afficher le type d'un fichier
int mon_cd(char **arguments,size_t taille); // Fonction qui permet de changer de répertoire

#endif
