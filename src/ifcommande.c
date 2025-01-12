#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "shell.h"
#include "external_command.h"
#include "ifcommande.h"
#include "commande_struct.h"



// Fonction pour parser une instruction if
bool is_if_statement(char **arguments, size_t taille) {
    // Vérifier si la taille est suffisante et si la commande est "if"
    if (taille < 4 || strcmp(arguments[0], "if") != 0)
        return false;

        // Vérifier si la commande contient un '{' et recuperer l'indice ou il se trouve
    size_t acc_ouv = 0;
    for (size_t i = 1; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) {
            acc_ouv = i;
            break;
        }
    }
    // Si on a pas
    if (acc_ouv == 0)
        return false;

    return true;
}

// Fonction pour parser complètement l'instruction if
int parse_if_command(char **arguments, size_t taille, IfCommand *if_cmd) {
    // Vérifier si c'est une instruction if
    if (!is_if_statement(arguments, taille))
        return 0;

    // Initialiser la structure IfCommand a 0
    memset(if_cmd, 0, sizeof(IfCommand));

    // Rechercher les indices de début et de fin des commandes de test et de commande
    size_t test_end = 0, cmd_start = 0, cmd_end = 0;
    size_t else_start = 0, else_end = 0;
    int brace_count = 0;

    // Rechercher les indices de début et de fin des commandes de test et de commande
    for (size_t i = 1; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) {
            test_end = i - 1;
            cmd_start = i + 1;
            break;
        }
    }

    // Rechercher les indices de fin des commandes de test et de commande
    brace_count = 1;
    for (size_t i = cmd_start; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) brace_count++;
        if (strcmp(arguments[i], "}") == 0) brace_count--;

        if (brace_count == 0) {
            cmd_end = i - 1;
            
            // Rechercher les indices de début et de fin des commandes else
            if (i + 2 < taille && strcmp(arguments[i + 1], "else") == 0 && strcmp(arguments[i + 2], "{") == 0) {
                else_start = i + 3;

                brace_count = 1;
                for (size_t j = else_start; j < taille; j++) {
                    if (strcmp(arguments[j], "{") == 0) brace_count++;
                    if (strcmp(arguments[j], "}") == 0) brace_count--;

                    if (brace_count == 0) {
                        else_end = j - 1;
                        break;
                    }
                }
            }
            break;
        }
    }

    // Vérifier si les indices sont valides
    if_cmd->test_command = malloc((test_end + 1) * sizeof(char *));
    if (if_cmd->test_command == NULL) {
        perror("malloc");
        return 0;
    }
    // Copier les arguments de test_command

    for (size_t i = 1; i <= test_end; i++) {
       
        if_cmd->test_command[i - 1] = strdup(arguments[i]);
    }  

    if_cmd->test_command[test_end] = NULL;
    if_cmd->test_size = test_end;
    if_cmd->true_command = malloc((cmd_end - cmd_start + 2) * sizeof(char *));
    if (if_cmd->true_command == NULL) {
        perror("malloc");
        return 0;
    }
    size_t true_cmd_idx = 0;
    for (size_t i = cmd_start; i <= cmd_end; i++) {
        if_cmd->true_command[true_cmd_idx++] = strdup(arguments[i]);
    }
    if_cmd->true_command[true_cmd_idx] = NULL;
    if_cmd->true_size = true_cmd_idx;

    if (else_start > 0 && else_end > 0) {
        if_cmd->false_command = malloc((else_end - else_start + 2) * sizeof(char *));
        size_t false_cmd_idx = 0;
        for (size_t i = else_start; i <= else_end; i++) {
            if_cmd->false_command[false_cmd_idx++] = strdup(arguments[i]);
        }
        if_cmd->false_command[false_cmd_idx] = NULL;

        if_cmd->false_size = false_cmd_idx;
    }

    return 1;
}

/* Fonction pour exécuter une instruction if 
    ->execute d'abord la commande de test 
        -> si la commande fonctionne on verifie si c'est une commande structurée avec des points virgules
            -> si c'est le cas on execute la sequence
            -> sinon on execute la commande
        -> si la commande ne fonctionne pas on execute la commande false si elle existe
        -> si la commande false n'existe pas on retourne 0
*/


// Fonction pour exécuter une commande conditionnelle en fonction d'un test
int execute_if_command(IfCommand *if_cmd)
{
    // Exécute la commande de test et récupère le résultat
    int test_result = execute_command(if_cmd->test_command, if_cmd->test_size);

    // Si le résultat du test est 0, exécute la commande "true_command"
    if (test_result == 0)
    {
        return execute_command(if_cmd->true_command, if_cmd->true_size);
    }
    // Sinon, si "false_command" n'est pas NULL, exécute "false_command"
    else if (if_cmd->false_command != NULL)
    {
        return execute_command(if_cmd->false_command, if_cmd->false_size);
    }

    // Retourne 0 par défaut si aucune commande "false_command" n'est exécutée
    return 0;
}

   // Fonction pour libérer la mémoire d'une structure IfCommand
    
void free_if_command(IfCommand *if_cmd) {

        // Libère la mémoire des commandes de test
    if (if_cmd->test_command) {
        for (size_t i = 0; i < if_cmd->test_size; i++) {
            free(if_cmd->test_command[i]);
        }
        free(if_cmd->test_command);
    }
        // Libère la mémoire des commandes à exécuter si la condition est vraie

    if (if_cmd->true_command) {
        for (size_t i = 0; i < if_cmd->true_size; i++) {
            free(if_cmd->true_command[i]);
        }
        free(if_cmd->true_command);
    }
      // Libère la mémoire des commandes à exécuter si la condition est fausse
    if (if_cmd->false_command) {
        for (size_t i = 0; i < if_cmd->false_size; i++) {
            free(if_cmd->false_command[i]);
        }
        free(if_cmd->false_command);
    }
}
