#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>

// Définition des couleurs pour le prompt
#define ANSI_GREEN "\001\033[32m\002"
#define ANSI_RED "\001\033[91m\002"
#define ANSI_BLUE "\001\033[34m\002"
#define ANSI_CYAN "\001\033[36m\002"
#define ANSI_RESET "\001\033[00m\002"

// Définition des types de commandes
typedef enum {
    CD,
    PWD,
    FTYPE,
    FOR,
    EXTERNE,
    EXIT
} AllCommands;

AllCommands get_command_type(const char *command);  // Fonction qui retourne le type de la commande
int execute_command(char **arguments, size_t taille);  // Fonction qui exécute la commande

void tronquer_repertoire(const char *cwd, char *output, size_t max_len);  // Fonction qui tronque le chemin du répertoire courant
void construire_prompt(char *prompt, size_t taille, int last_status, const char *cwd);  // Fonction qui construit le prompt
char **parse_command(char *command, size_t *taille);  // Fonction qui parse la commande
int contains_pipe(char **args, size_t taille);  // Fonction qui vérifie si la commande contient un pipe

#endif
