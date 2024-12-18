#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "shell.h"
#include "external_command.h"
#include "ifcommande.h"
#include "commande_struct.h"



// Fonction pour parser une instruction if
bool is_if_statement(char **arguments, size_t taille)
{
    // Vérifier si la première commande est "if"
    if (taille < 4 || strcmp(arguments[0], "if") != 0)
        return false;

    // Trouver l'accolade ouvrante
    size_t acc_ouv = 0;
    for (size_t i = 1; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) {
            acc_ouv = i;
            break;
        }
    }

    // Si pas d'accolade ouvrante trouvée
    if (acc_ouv == 0)
        return false;

    return true;
}

// Fonction pour parser complètement l'instruction if
int parse_if_command(char **arguments, size_t taille, IfCommand *if_cmd)
{
    if (!is_if_statement(arguments, taille))
        return 0;  // Ce n'est pas une instruction if

    // Initialiser la structure
    memset(if_cmd, 0, sizeof(IfCommand));

    // Trouver les index des différentes parties
    size_t test_end = 0, cmd_start = 0, cmd_end = 0;
    size_t else_start = 0, else_end = 0;
    int brace_count = 0;

    // Trouver la fin de la commande de test et le début du bloc de commandes
    for (size_t i = 1; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) {
            test_end = i - 1;
            cmd_start = i + 1;
            break;
        }
    }

    // Parcourir pour trouver la fin du bloc de commandes et potentiellement l'else
    brace_count = 1;
    for (size_t i = cmd_start; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) brace_count++;
        if (strcmp(arguments[i], "}") == 0) brace_count--;

        if (brace_count == 0) {
            cmd_end = i - 1;

            // Vérifier s'il y a un else
            if (i + 2 < taille && 
                strcmp(arguments[i+1], "else") == 0 && 
                strcmp(arguments[i+2], "{") == 0) {
                else_start = i + 3;
                
                // Trouver la fin du bloc else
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

    // Allouer et copier la commande de test
    if_cmd->test_command = malloc((test_end + 1) * sizeof(char *));
    for (size_t i = 1; i <= test_end; i++) {
        if_cmd->test_command[i-1] = strdup(arguments[i]);
    }
    if_cmd->test_command[test_end] = NULL;
    if_cmd->test_size = test_end;

    // Allouer et copier la commande principale
    if_cmd->true_command = malloc((cmd_end - cmd_start + 2) * sizeof(char *));
    size_t true_cmd_idx = 0;
    for (size_t i = cmd_start; i <= cmd_end; i++) {
        if_cmd->true_command[true_cmd_idx++] = strdup(arguments[i]);
    }
    if_cmd->true_command[true_cmd_idx] = NULL;
    if_cmd->true_size = true_cmd_idx;

    // Allouer et copier la commande else si elle existe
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

// Fonction pour exécuter une instruction if
int execute_if_command(IfCommand *if_cmd)
{
    // Exécuter la commande de test

    int test_result = execute_command(if_cmd->test_command, if_cmd->test_size);

    // Si le test réussit (code de retour 0)
    if (test_result == 0) {
        // if (contains_pipe(if_cmd->true_command, if_cmd->true_size)) {
        //     return execute_pipelines(if_cmd->true_command);
        // }
          
        if (contains_pointVirgule(if_cmd->true_command, if_cmd->true_size)) {
         
         
            return execute_sequence(if_cmd->true_command);
        }
        else {
         return execute_command(if_cmd->true_command, if_cmd->true_size);
       
        }
    }
    // Si le test échoue et qu'un bloc else existe
    else if (if_cmd->false_command != NULL) {
          if (contains_pointVirgule(if_cmd->false_command, if_cmd->false_size)) {
            return execute_sequence(if_cmd->false_command);
        } else {
        return execute_command(if_cmd->false_command, if_cmd->false_size);
        }
    }
    else {
        return 0;
    }


}

// Fonction pour libérer la mémoire d'une structure IfCommand
void free_if_command(IfCommand *if_cmd)
{
    // Libérer la commande de test
    if (if_cmd->test_command) {
        for (size_t i = 0; i < if_cmd->test_size; i++) {
            free(if_cmd->test_command[i]);
        }
        free(if_cmd->test_command);
    }

    // Libérer la commande principale
    if (if_cmd->true_command) {
        for (size_t i = 0; i < if_cmd->true_size; i++) {
            free(if_cmd->true_command[i]);
        }
        free(if_cmd->true_command);
    }

    // Libérer la commande else
    if (if_cmd->false_command) {
        for (size_t i = 0; i < if_cmd->false_size; i++) {
            free(if_cmd->false_command[i]);
        }
        free(if_cmd->false_command);
    }
}