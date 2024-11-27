#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <limits.h>
#include "command_utils.h"

int my_for(char *ref, char *commande) {
    if (ref == NULL || commande == NULL) {
        fprintf(stderr, "Répertoire ou commande non spécifiés.\n");
        return -1;
    }

    DIR *dirp;
    struct dirent *entry;
    char path[PATH_MAX];

    dirp = opendir(ref);

    if (dirp == NULL) {
        return -1;
    }

    while ((entry = readdir(dirp)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
            if (snprintf(path, sizeof(path), "%s/%s", ref, entry->d_name) >= PATH_MAX) {
                fprintf(stderr, "Chemin trop long : %s/%s\n", ref, entry->d_name);
                continue;
            }
            if (commande_externe(path, commande) == -1) {
                printf("Erreur\n");
            }
        }
    }

    closedir(dirp);

    return 0;
}
