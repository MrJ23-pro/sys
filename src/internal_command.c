#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <dirent.h>
#include <string.h>
#include <limits.h> //pour PATH_MAX
#include <errno.h>
#include <libgen.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "internal_command.h"

// Fonction qui permet d'afficher le contenu du répertoire courant
int mon_pwd(size_t taille)
{
    if (taille >1){
        perror("pwd: too many arguments\n"); // Affichage d'un message d'erreur
        return 1;
    }
    char path[PATH_MAX];  // Déclaration d'un tableau de char de taille PATH_MAX

    if (getcwd(path, sizeof(path)) == NULL) // Si la fonction getcwd renvoie NULL, cela signifie qu'il y a eu une erreur
   
    {
        perror("getcwd"); 
        return 1;
    }

    if (write(1, path, strlen(path)) < 0) // Si la fonction write renvoie -1, cela signifie qu'il y a eu une erreur
   
    {
        perror("write");
        return 1;
    }

    if (write(1, "\n", 1) < 0) // Si la fonction write renvoie -1, cela signifie qu'il y a eu une erreur
   
    {
        perror("write");
        return 1;
    }

    return 0;
}
// Fonction qui permet d'afficher le contenu du répertoire courant
int exit_shell(int result, char **arguments,size_t taille)
{
    if (taille > 2) // Si la taille est supérieure à 2
    {
        perror("exit: too many arguments\n"); // Affichage d'un message d'erreur
        return 1;
    }
    int exit_value = result; // Valeur de retour par défaut

    if (arguments != NULL && arguments[1] != NULL) // Si l'argument n'est pas NULL
    {
        char *endptr; // Déclaration d'un pointeur sur char
        long value = strtol(arguments[1], &endptr, 10); // Conversion de la chaine de caractère en long
        if (*endptr == '\0') // Si le pointeur est égal à la fin de la chaine de caractère
        {
            exit_value = (int)value; // La valeur de retour est égale à la valeur convertie
        }
        
    }

    if (arguments != NULL) // Si l'argument n'est pas NULL
    {
        free(arguments); // Libération de la mémoire
    }

    clear_history(); // Efface l'historique de la ligne de commande
    exit(exit_value); // Sortie du programme
}

// Fonction qui permet d'afficher le contenu du répertoire courant
int ftype(char **ref, size_t taille)
    {
    if (taille > 2) // Si la taille est supérieure à 2
    {
        perror("ftype: too many arguments\n"); // Affichage d'un message d'erreur
        return 1;
    }
    if (ref[1] == NULL) // Si l'argument est NULL
    {
        printf("Pas d'arguments\n"); // Affichage d'un message d'erreur
        return 1;
    }
    struct stat st; // Déclaration d'une structure stat
    if (lstat(ref[1], &st) != 0) // Si la fonction lstat renvoie -1
    {
        perror("ftype"); // Affichage d'un message d'erreur
        return 1;
    }

// Si le fichier est un fichier régulier
    if (S_ISREG(st.st_mode))
    {
        if (write(STDOUT_FILENO, "regular file\n", 13) < 0) // Si la fonction write renvoie -1->Erreur
       
        {
            return 1;
        }
    }
    // Si le fichier est un répertoire
    else if (S_ISDIR(st.st_mode))
    {
        if (write(STDOUT_FILENO, "directory\n", 10) < 0)// Si la fonction write renvoie -1->Erreur
        {
            return 1;
        }
    }
    // Si le fichier est un lien symbolique
    else if (S_ISLNK(st.st_mode))
    {
        if (write(STDOUT_FILENO, "symbolic link\n", 14) < 0)// Si la fonction write renvoie -1->Erreur
        {
            return 1;
        }
    }
    //Si le fichier est un tube nommé
    else if (S_ISFIFO(st.st_mode))
    {
        if (write(STDOUT_FILENO, "named pipe\n", 11) < 0)// Si la fonction write renvoie -1->Erreur
        {
            return 1;
        }
    }
    else
    {
        if (write(STDOUT_FILENO, "other\n", 6) < 0) // Si la fonction write renvoie -1->Erreur
        {
            return 1;
        }
    }
    return 0;
}

// Fonction qui permet d'afficher le contenu du répertoire courant
int mon_cd(char **arguments,size_t taille)
{
    char cwd[PATH_MAX]; // Déclaration d'un tableau de char de taille PATH_MAX

    if (getcwd(cwd, sizeof(cwd)) == NULL) // Si la fonction getcwd renvoie NULL, cela signifie qu'il y a eu une erreur
    {
        perror("getcwd"); // Affichage d'un message d'erreur
        return 1;
    }
    if (taille>2){ // Si la taille est supérieure à 2
        perror("cd: too many arguments"); // Affichage d'un message d'erreur
        return 1;
    }

    if (arguments[1] == NULL) // Si l'argument est NULL 
    {
        char *home = getenv("HOME"); // Déclaration d'un pointeur sur char
        if (home == NULL) //Si le pointeur est null
        {
            return 1;
        }

        setenv("OLDPWD", cwd, 1); // Définit une variable d'environnement

        if (chdir(home) < 0) // Si la fonction chdir renvoie -1 -> Erreur
        {
            perror("chdir");
            return 1;
        }
        return 0;
    }

    if (strcmp(arguments[1], "-") == 0) // Si les deux chaines de caractères sont égales
    {
        char *oldpwd = getenv("OLDPWD"); // Déclaration d'un pointeur sur char
        if (oldpwd == NULL) // Si le pointeur est null
        {
            return 1;
        }

        if (chdir(oldpwd) < 0) // Si la fonction chdir renvoie -1 -> Erreur
        {
            perror("chdir");
            return 1;
        }

        setenv("OLDPWD", cwd, 1); // Définit une variable d'environnement
        return 0;
    }

    struct stat st; // Déclaration d'une structure stat
    if (stat(arguments[1], &st) != 0 || !S_ISDIR(st.st_mode)) // Si la fonction stat renvoie -1 ou si le fichier n'est pas un répertoire->Erreur
    {
        perror("stat");
        return 1;
    }

    setenv("OLDPWD", cwd, 1); // Définit une variable d'environnement

    if (chdir(arguments[1]) < 0) // Si la fonction chdir renvoie -1 -> Erreur
    {
        perror("chdir");
        return 1;
    }

    return 0;
}
