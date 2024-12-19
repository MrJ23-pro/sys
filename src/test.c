#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ifcommande.h"



// Fonction pour afficher le contenu d'une commande IfCommand pour le débogage
void print_if_command(IfCommand *if_cmd) {
    printf("=== IfCommand Debug ===\n");

    printf("Test Command:\n");
    for (size_t i = 0; i < if_cmd->test_size; i++) {
        printf("  %s\n", if_cmd->test_command[i]);
    }

    printf("True Command:\n");
    for (size_t i = 0; i < if_cmd->true_size; i++) {
        printf("  %s\n", if_cmd->true_command[i]);
    }

    if (if_cmd->false_command != NULL) {
        printf("False Command:\n");
        for (size_t i = 0; i < if_cmd->false_size; i++) {
            printf("  %s\n", if_cmd->false_command[i]);
        }
    }

    printf("=======================\n");
}

// Cas de test 1 : Instruction complète avec else
void test_parse_if_with_else() {
    char *arguments[] = {"if", "[", "-f", "file.txt", "]", "{", "echo", "File exists", "}", "else", "{", "echo", "File not found", "}"};
    size_t taille = sizeof(arguments) / sizeof(arguments[0]);
    IfCommand if_cmd;

    if (parse_if_command(arguments, taille, &if_cmd)) {
        printf("Test 1 Passed: Parsed successfully.\n");
        print_if_command(&if_cmd);
        free_if_command(&if_cmd);
    } else {
        printf("Test 1 Failed: Parse error.\n");
    }
}

// Cas de test 2 : Instruction complète sans else
void test_parse_if_without_else() {
    char *arguments[] = {"if", "[", "-f", "file.txt", "]", "{", "echo", "File exists", "}"};
    size_t taille = sizeof(arguments) / sizeof(arguments[0]);
    IfCommand if_cmd;

    if (parse_if_command(arguments, taille, &if_cmd)) {
        printf("Test 2 Passed: Parsed successfully.\n");
        print_if_command(&if_cmd);
        free_if_command(&if_cmd);
    } else {
        printf("Test 2 Failed: Parse error.\n");
    }
}

// Cas de test 3 : Syntaxe incorrecte (pas de accolades)
void test_parse_if_missing_braces() {
    char *arguments[] = {"if", "[", "-f", "file.txt", "]", "echo", "File exists"};
    size_t taille = sizeof(arguments) / sizeof(arguments[0]);
    IfCommand if_cmd;

    if (parse_if_command(arguments, taille, &if_cmd)) {
        printf("Test 3 Failed: Parsed incorrectly.\n");
        print_if_command(&if_cmd);
        free_if_command(&if_cmd);
    } else {
        printf("Test 3 Passed: Detected syntax error.\n");
    }
}

// Cas de test 4 : Accolades déséquilibrées
void test_parse_if_unbalanced_braces() {
    char *arguments[] = {"if", "[", "-f", "file.txt", "]", "{", "echo", "File exists"};
    size_t taille = sizeof(arguments) / sizeof(arguments[0]);
    IfCommand if_cmd;

    if (parse_if_command(arguments, taille, &if_cmd)) {
        printf("Test 4 Failed: Parsed incorrectly.\n");
        print_if_command(&if_cmd);
        free_if_command(&if_cmd);
    } else {
        printf("Test 4 Passed: Detected unbalanced braces.\n");
    }
}

// Cas de test 5 : Entrée vide
void test_parse_if_empty_input() {
    char *arguments[] = {};
    size_t taille = 0;
    IfCommand if_cmd;

    if (parse_if_command(arguments, taille, &if_cmd)) {
        printf("Test 5 Failed: Parsed incorrectly.\n");
        print_if_command(&if_cmd);
        free_if_command(&if_cmd);
    } else {
        printf("Test 5 Passed: Detected empty input.\n");
    }
}
void test_parse_nested_command() {
    // Exemple de commande complexe avec boucles imbriquées
    char *arguments[] = {
        "for", "D", "in", ".", "{",
            "if", "[", "-d", "$D", "]", "{",
                "for", "F", "in", "$D", "{",
                     "if", "[", "-f", "$F", "]", "{",
                        "echo", "TRUE",
                     "}",
                 "}",
            "}", 
            "else","{",
                "echo ", "FALSE",
            "}",
        "}"
    };
    size_t taille = sizeof(arguments) / sizeof(arguments[0]);
    IfCommand if_cmd;

    // Valider la commande avec la fonction existante
    if (parse_if_command(arguments, taille, &if_cmd)) {
        printf("Nested Command Test Passed: Parsed successfully.\n");
        print_if_command(&if_cmd);
        free_if_command(&if_cmd); // Libérer les ressources allouées
    } else {
        printf("Nested Command Test Failed: Parse error.\n");
    }
}


int main() {
    test_parse_if_with_else();
    test_parse_if_without_else();
    test_parse_if_missing_braces();
    test_parse_if_unbalanced_braces();
    test_parse_if_empty_input();
    test_parse_nested_command();
    return 0;
}
