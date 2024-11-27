#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <readline/readline.h>
#include <readline/history.h>

#include "command_utils.h"
#include "command_iterative.h"
#include "commands.h"

int main() {
    char *commande;
    int result = 0;

    // Exemple : boucle initiale avec une commande "my_for" par défaut
    result = my_for(".", "ls");

    while (1) {
        commande = readline("\nfsh(JK)> ");
        if (commande == NULL) {
            exit_shell(result);
        }

        if (*commande != '\0') {
            add_history(commande);
        }

        if (strcmp(commande, "pwd") == 0) {
            result = mon_pwd();
        } else if (strncmp(commande, "cd", 2) == 0) {
            char *ref = commande + 3;
            result = mon_cd(ref);
        } else if (strcmp(commande, "exit") == 0) {
            free(commande);
            exit_shell(result);
        } else if (strncmp(commande, "ftype", 5) == 0) {
            char *ref = commande + 6;
            result = ftype(ref);
        } else if (strncmp(commande, "ls", 2) == 0) {
            char *ref = commande + 3;
            result = commande_externe(ref, "ls");
        } else if (strncmp(commande, "cat", 3) == 0) {
            char *ref = commande + 4;
            result = commande_externe(ref, "cat");
        } else if (strncmp(commande, "cp", 2) == 0) {
            char *ref = commande + 3;
            result = commande_externe(ref, "cp");
        } else if (strncmp(commande, "mv", 2) == 0) {
            char *ref = commande + 3;
            result = commande_externe(ref, "mv");
        } else if (strncmp(commande, "rm", 2) == 0) {
            char *ref = commande + 3;
            result = commande_externe(ref, "rm");
        } else if (strncmp(commande, "mkdir", 5) == 0) {
            char *ref = commande + 6;
            result = commande_externe(ref, "mkdir");
        } else if (strncmp(commande, "rmdir", 5) == 0) {
            char *ref = commande + 6;
            result = commande_externe(ref, "rmdir");
        } else {
            write(STDOUT_FILENO, "commande non reconnue\n", 23);
        }

        free(commande);
    }

    return 0;
}
