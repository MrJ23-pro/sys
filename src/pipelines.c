#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "pipelines.h"
#include "external_command.h"

/*
    * Fonction pour exécuter une commande avec des pipes
    * cmd : tableau d'arguments
    * Retourne 0 si la commande a été exécutée avec succès, 1 sinon
*/
int execute_pipelines(char **cmd)
{
    // On Compte le nombre de commandes (séparées par des pipes)
    int cmd_start = 0; // Indice de début de la commande
    int cmd_count = 1; // Nombre de commandes
    for (int i = 0; cmd[i] != NULL; i++) { // On Parcour les arguments
        if (strcmp(cmd[i], "|") == 0) { // Si on trouve
            cmd_count++; // On incrémente le nombre de commandes
        }
    }

    int pipes[cmd_count-1][2]; // Création d'un Tableau de pipes
    int current_cmd = 0; // Indice de la commande courante
    int cmd_index = 0; // Indice de l'argument courant

    while (current_cmd < cmd_count) { // Tant qu'on a pas parcouru toutes les commandes
        // Création du pipe pour la commande courante
        if (current_cmd < cmd_count - 1) {
            if (pipe(pipes[current_cmd]) < 0) {
                perror("pipe");
                return 1;
            }
        }

        pid_t pid = fork(); // Création d un processus fils
        if (pid == 0) { 
            // Processus fils
           
            if (current_cmd > 0) { // Configuration de  l'entrée à partir du pipe précédent
                dup2(pipes[current_cmd-1][0], STDIN_FILENO); // Duplique l'entrée standard
            }
            
            if (current_cmd < cmd_count - 1) { // Configure la sortie vers le pipe actuel
                dup2(pipes[current_cmd][1], STDOUT_FILENO); // Duplique la sortie standard
            }

            // Fermeture de tous les pipes
            for (int i = 0; i < cmd_count-1; i++) {
                close(pipes[i][0]);
                close(pipes[i][1]);
            }
 
            // On construit la commande à exécuter
            char *args[BUFFER_SIZE];
            int arg_index = 0; // Indice de l'argument courant
            while (cmd[cmd_index] != NULL && strcmp(cmd[cmd_index], "|") != 0) { // Tant que l'argument n'est pas NULL et n'est pas un pipe
                args[arg_index++] = cmd[cmd_index++]; // On ajoute l'argument à la commande
            }
            args[arg_index] = NULL; // On termine la commande par NULL

            // On exécute la commande
            execvp(args[0], args); // On exécute la commande
            perror("execvp");
            exit(1);
        }

        if (current_cmd > 0) { // Fermer le pipe précédent
            close(pipes[current_cmd-1][0]); 
            close(pipes[current_cmd-1][1]);
        }

        // On avance à la prochaine commande    
        while (cmd[cmd_index] != NULL && strcmp(cmd[cmd_index], "|") != 0) { // Tant que l'argument n'est pas NULL et n'est pas un pipe
            cmd_index++; // On avance à l'argument suivant
        }
        if (cmd[cmd_index] != NULL) { // Si l'argument n'est pas NULL
            cmd_index++; // On saute  le '|'
        }
        current_cmd++; // On passe à la commande suivante
    }

    // On attend que tous les processus fils se terminent
    for (int i = 0; i < cmd_count; i++) {
        wait(NULL);
    }

    return 0;
}
