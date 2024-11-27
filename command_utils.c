#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "command_utils.h"

int commande_externe(char *ref, char *commande) {
    pid_t pid = fork();
    if (pid < 0) {
        return -1;
    }
    if (pid == 0) {
        char *argv[BUFFER_SIZE];
        argv[0] = commande;
        char *espacement = strtok(ref, " ");
        int i = 1;
        while (espacement != NULL) {
            argv[i++] = espacement;
            espacement = strtok(NULL, " ");
        }
        argv[i] = NULL;
        execvp(argv[0], argv);
        exit(EXIT_FAILURE);
    } else {
        wait(NULL);
    }
    return 0;
}

int exit_shell(int val) {
    exit(val);
}
