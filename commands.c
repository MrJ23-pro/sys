#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>
#include <limits.h>
#include <stdlib.h>
#include <errno.h>
#include "commands.h"

int mon_pwd() {
    char path[PATH_MAX];
    if (getcwd(path, sizeof(path)) == NULL) {
        return -1;
    }
    if (write(1, path, strlen(path)) < 0) {
        return -1;
    }
    if (write(1, "\n", 1) < 0) {
        return -1;
    }
    return 0;
}

int mon_cd(char *ref) {
    struct stat st;

    if (ref == NULL) {
        return -1;
    }
    if (strcmp(ref, "-") == 0) {
        return chdir("..");
    }
    if (stat(ref, &st) != 0 || !S_ISDIR(st.st_mode)) {
        return -1;
    }
    return chdir(ref);
}

int ftype(char *ref) {
    struct stat st;
    if (stat(ref, &st) != 0) {
        write(STDOUT_FILENO, "La référence n'existe pas\n", 29);
        return -1;
    }
    if (S_ISREG(st.st_mode)) {
        write(STDOUT_FILENO, "fichier régulier\n", 19);
    } else if (S_ISDIR(st.st_mode)) {
        write(STDOUT_FILENO, "répertoire\n", 13);
    } else if (S_ISLNK(st.st_mode)) {
        write(STDOUT_FILENO, "lien symbolique\n", 17);
    } else {
        write(STDOUT_FILENO, "inconnue\n", 10);
    }
    return 0;
}
