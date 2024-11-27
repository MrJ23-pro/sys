#include <stdio.h>


#ifndef SHELL_H
#define SHELL_H

#define BUFFER_SIZE 100 

void tronquer_repertoire(const char *cwd, char *output, size_t max_len);
void construire_prompt(char *prompt, size_t taille, int last_status, const char *cwd);
char **parse_command(char *command, size_t *taille);



#endif
