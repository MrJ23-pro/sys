#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "shell.h"
#include "external_command.h"
#include "ifcommande.h"
#include "commande_struct.h"

// Fonction pour vérifier une condition avec des crochets
bool is_condition(char **arguments, size_t taille) {
    if (taille < 3) return false;
    if (strcmp(arguments[0], "[") == 0 && strcmp(arguments[taille - 1], "]") == 0) {
        return true;
    }
    return false;
}

// Fonction pour valider l'équilibre des accolades
bool validate_braces(char **arguments, size_t taille) {
    int brace_count = 0;
    for (size_t i = 0; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) brace_count++;
        if (strcmp(arguments[i], "}") == 0) brace_count--;
        if (brace_count < 0) return false;
    }
    return brace_count == 0;
}

// Fonction pour vérifier si une boucle for est détectée
bool is_for_loop(char **arguments, size_t taille) {
    if (taille >= 4 && strcmp(arguments[0], "for") == 0 && strcmp(arguments[2], "in") == 0) {
        return true;
    }
    return false;
}

// Fonction pour parser une instruction if
bool is_if_statement(char **arguments, size_t taille) {
    if (taille < 4 || strcmp(arguments[0], "if") != 0)
        return false;

    size_t acc_ouv = 0;
    for (size_t i = 1; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) {
            acc_ouv = i;
            break;
        }
    }

    if (acc_ouv == 0)
        return false;

    return true;
}

// Fonction pour parser complètement l'instruction if
int parse_if_command(char **arguments, size_t taille, IfCommand *if_cmd) {
    if (!is_if_statement(arguments, taille))
        return 0;

    memset(if_cmd, 0, sizeof(IfCommand));

    size_t test_end = 0, cmd_start = 0, cmd_end = 0;
    size_t else_start = 0, else_end = 0;
    int brace_count = 0;

    for (size_t i = 1; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) {
            test_end = i - 1;
            cmd_start = i + 1;
            break;
        }
    }

    brace_count = 1;
    for (size_t i = cmd_start; i < taille; i++) {
        if (strcmp(arguments[i], "{") == 0) brace_count++;
        if (strcmp(arguments[i], "}") == 0) brace_count--;

        if (brace_count == 0) {
            cmd_end = i - 1;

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

    if_cmd->test_command = malloc((test_end + 1) * sizeof(char *));
    if (if_cmd->test_command == NULL) {
        perror("malloc");
        return 0;
    }
    for (size_t i = 1; i <= test_end; i++) {
        // if (arguments[i]=='[' || arguments[i]==']'){
        //     continue;
        // }
        if_cmd->test_command[i - 1] = strdup(arguments[i]);
    }
    //print test_command
    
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
    //  for(size_t i = 0; i < true_cmd_idx; i++){
    //     printf("%s\n", if_cmd->true_command[i]);
    // }

    if (else_start > 0 && else_end > 0) {
        if_cmd->false_command = malloc((else_end - else_start + 2) * sizeof(char *));
        size_t false_cmd_idx = 0;
        for (size_t i = else_start; i <= else_end; i++) {
            if_cmd->false_command[false_cmd_idx++] = strdup(arguments[i]);
        }
        if_cmd->false_command[false_cmd_idx] = NULL;
    //        for(size_t i = 0; i < false_cmd_idx; i++){
    //     printf("%s\n", if_cmd->false_command[i]);
    // }
        if_cmd->false_size = false_cmd_idx;
    }

    return 1;
}

// Fonction pour exécuter une instruction if
int execute_if_command(IfCommand *if_cmd) {

    //          for(size_t i = 0; i < if_cmd->test_size; i++){
    //     printf("%s\n", if_cmd->test_command[i]);
    // }
    int test_result = execute_command(if_cmd->test_command, if_cmd->test_size);
    if (test_result == 0) {
        if (contains_pointVirgule(if_cmd->true_command, if_cmd->true_size)) {
            return execute_sequence(if_cmd->true_command);
        }
        return execute_command(if_cmd->true_command, if_cmd->true_size);
    } else if (if_cmd->false_command != NULL) {
        if (contains_pointVirgule(if_cmd->false_command, if_cmd->false_size)) {
            return execute_sequence(if_cmd->false_command);
        }
        return execute_command(if_cmd->false_command, if_cmd->false_size);
    }

    return 0;
}

// Fonction pour libérer la mémoire d'une structure IfCommand
void free_if_command(IfCommand *if_cmd) {
    if (if_cmd->test_command) {
        for (size_t i = 0; i < if_cmd->test_size; i++) {
            free(if_cmd->test_command[i]);
        }
        free(if_cmd->test_command);
    }

    if (if_cmd->true_command) {
        for (size_t i = 0; i < if_cmd->true_size; i++) {
            free(if_cmd->true_command[i]);
        }
        free(if_cmd->true_command);
    }

    if (if_cmd->false_command) {
        for (size_t i = 0; i < if_cmd->false_size; i++) {
            free(if_cmd->false_command[i]);
        }
        free(if_cmd->false_command);
    }
}
