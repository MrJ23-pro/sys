#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "external_command.h"
#include "commande_struct.h"
#include "shell.h"

int execute_sequence(char **cmd)
{
    int current_cmd = 0; // Commande courante

    while (cmd[current_cmd] != NULL)
    {
        // Construire la commande actuelle
        char *args[BUFFER_SIZE];
        int arg_index = 0;

        // Extraire les arguments jusqu'au prochain ';' ou la fin
        while (cmd[current_cmd] != NULL && strcmp(cmd[current_cmd], ";") != 0)
        {
            args[arg_index++] = cmd[current_cmd++];
        }

        // Terminer la commande par NULL pour compatibilité avec execute_command
        args[arg_index] = NULL;

        // Passer au prochain argument après ';'
        if (cmd[current_cmd] != NULL && strcmp(cmd[current_cmd], ";") == 0)
        {
            current_cmd++;
        }

        // Appeler la fonction execute_command pour gérer la commande
        int result = execute_command(args, arg_index);

        // Gérer les erreurs éventuelles
        if (result != 0)
        {
            fprintf(stderr, "Erreur lors de l'exécution de la commande '%s' avec le code %d\n",
                    args[0], result);
        }
    }

    return 0;
}
