#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "external_command.h"
#include "internal_command.h"

// Fonction qui permet d'exécuter une commande externe
int commande_externe(char **ref)
{
    pid_t pid = fork(); // Création d'un processus fils
    if (pid < 0)        // Si la création du processus fils a échoué
    {
        perror("fork"); // Affichage du message d'erreur
        return 1;       // On sort de la fonction
    }

    if (pid == 0) // Si on est dans le processus fils
    {
        //printf("sssssssssss %s\n",*ref);
        execvp(ref[0], ref);              // On exécute la commande externed
          // On affiche la commande
        perror("execvp");                 // Si l'exécution a échoué, on affiche un message d'erreur
        exit_shell(EXIT_FAILURE, ref, 0); // On sort du shell
    }
    else
    {
        int status;               // Variable pour récupérer le statut du processus fils
        waitpid(pid, &status, 0); // On attend que le processus fils se termine

        if (WIFEXITED(status)) // Si le processus fils s'est terminé normalement
        {
            int return_code = WEXITSTATUS(status); // On récupère le code de retour du processus fils

            return return_code; // On retourne le code de retour
        }
    }
    return 1; // Erreur trouvée dans la commande
}
