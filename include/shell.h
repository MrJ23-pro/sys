#include <stdio.h>


#ifndef SHELL_H // Si la macro SHELL_H n'est pas définie
#define SHELL_H // On la définit de manière à ce que le fichier ne soit pas inclus plusieurs fois






#define ANSI_GREEN "\001\033[32m\002" // \001 et \002 sont utilisés pour éviter des problèmes de coloration du texte
#define ANSI_RED "\001\033[91m\002" // Couleur rouge
#define ANSI_BLUE "\001\033[34m\002" // Couleur bleue
#define ANSI_CYAN "\001\033[36m\002" // Couleur cyan
#define ANSI_RESET "\001\033[00m\002" // Réinitialisation de la couleur du texte

// Définition des commandes
typedef enum {
    CD,
    PWD,
    FTYPE,
    FOR,
    EXTERNE,
    EXIT,
    IF
    
} AllCommands; // Enumération des commandes possibles

AllCommands get_command_type(const char *command); // Fonction qui retourne le type de commande
int execute_command(char **arguments, size_t taille); // Fonction qui exécute la commande

void tronquer_repertoire(const char *cwd, char *output, size_t max_len); // Fonction qui tronque le chemin du répertoire courant
void construire_prompt(char *prompt, size_t taille, int last_status, const char *cwd); // Fonction qui construit le prompt
char **parse_command(char *command, size_t *taille); // Fonction qui parse la commande
int contains_pipe(char **args, size_t taille); // Fonction qui vérifie si la commande contient un pipe
int contains_pointVirgule(char **args, size_t taille); // Fonction qui vérifie si la commande contient un point-virgule

int contains_redirection(char **arg, size_t *taille); // Fonction qui vérifie si la commande contient une redirection



#endif