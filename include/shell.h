#include <stdio.h>


#ifndef SHELL_H
#define SHELL_H






#define ANSI_GREEN "\001\033[32m\002"
#define ANSI_RED "\001\033[91m\002"
#define ANSI_BLUE "\001\033[34m\002"
#define ANSI_CYAN "\001\033[36m\002"
#define ANSI_RESET "\001\033[00m\002"

typedef enum {
    CD,
    PWD,
    FTYPE,
    FOR,
    EXTERNE,
    EXIT
    
} AllCommands;

AllCommands get_command_type(const char *command);
int execute_command(char **arguments, size_t taille);

void tronquer_repertoire(const char *cwd, char *output, size_t max_len);
void construire_prompt(char *prompt, size_t taille, int last_status, const char *cwd);
char **parse_command(char *command, size_t *taille);




#endif
