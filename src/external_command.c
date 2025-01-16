#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <string.h>
#include "external_command.h"
#include "internal_command.h"

// Fonction qui permet d'exécuter une commande externe
// ref : tableau contenant la commande et ses arguments
// Retourne le code de sortie de la commande ou un code d'erreur
int commande_externe(char **ref)
{
    pid_t pid = fork();
    int status;

    if (pid == -1)
    {
        perror("fork");
        return 1;
    }
    else if (pid == 0)
    {
        execvp(ref[0], ref);
        perror("execvp");
        exit_shell(1, NULL, 0);
    }
    else
    {
        // Dans le processus parent
        pid_t wait_result;
        
        // Boucle pour gérer l'interruption de waitpid par SIGINT
        while ((wait_result = waitpid(pid, &status, 0)) == -1)
        {
            if (errno != EINTR) // Si l'erreur n'est pas une interruption
            {
                perror("waitpid");
                return 1;
            }
            // Si c'est EINTR (interruption), on continue la boucle
        }

        // Si le processus a été terminé par un signal
        if (WIFSIGNALED(status))
        {
            // Mettre à jour la variable globale appropriée selon le signal
            extern volatile sig_atomic_t command_interrupted; // Indique si une commande a été interrompue
            extern volatile sig_atomic_t sigint_structured; // Indique si un SIGINT structuré a été détecté
            
            if (WTERMSIG(status) == SIGINT) {
                sigint_structured = 1;
            } else {
                command_interrupted = 1;
            }
            return 255;
        }

        return WEXITSTATUS(status);
    }
}
