#ifndef IFCOMMANDE_H
#define IFCOMMANDE_H

#include <stdbool.h>
#include <stddef.h>

// Structure pour stocker les informations d'une instruction if
typedef struct {
    char **test_command;      // Commande de test
    char **true_command;      // Commande à exécuter si le test réussit
    char **false_command;     // Commande à exécuter si le test échoue (optionnel)
    size_t test_size;         // Taille de la commande de test
    size_t true_size;         // Taille de la commande true
    size_t false_size;        // Taille de la commande false
} IfCommand;

// Fonction pour vérifier si c'est une instruction if
bool is_if_statement(char **arguments, size_t taille) ;

// Fonction pour parser complètement l'instruction if
int parse_if_command(char **arguments, size_t taille, IfCommand *if_cmd);

// Fonction pour exécuter une instruction if
int execute_if_command(IfCommand *if_cmd);

// Fonction pour libérer la mémoire d'une structure IfCommand
void free_if_command(IfCommand *if_cmd);

#endif // IFCOMMANDE_H