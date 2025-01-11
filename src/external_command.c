#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <string.h>
#include "external_command.h"
#include "internal_command.h"

// Fonction qui permet d'exécuter une commande externe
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
        exit(1);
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
            extern volatile sig_atomic_t command_interrupted;
            extern volatile sig_atomic_t sigint_structured;
            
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
// }
// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>
// #include <sys/wait.h>
// #include "external_command.h"
// #include "internal_command.h"

// // Fonction qui permet d'exécuter une commande externe
// int commande_externe(char **ref)
// {
//     pid_t pid = fork(); // Création d'un processus fils
//     if (pid < 0)        // Si la création du processus fils a échoué
//     {
//         perror("fork"); // Affichage du message d'erreur
//         return 1;       // On sort de la fonction
//     }

//     if (pid == 0) // Si on est dans le processus fils
//     {
//         execvp(ref[0], ref);              // On exécute la commande externed
//           // On affiche la commande
//         perror("execvp");                 // Si l'exécution a échoué, on affiche un message d'erreur
//         exit_shell(EXIT_FAILURE, ref, 0); // On sort du shell
//     }
//     else
//     {
//         int status;               // Variable pour récupérer le statut du processus fils
//         waitpid(pid, &status, 0); // On attend que le processus fils se termine

//         if (WIFEXITED(status)) // Si le processus fils s'est terminé normalement
//         {
//             int return_code = WEXITSTATUS(status); // On récupère le code de retour du processus fils

//             return return_code; // On retourne le code de retour
//         }
//     }
//     return 1; // Erreur trouvée dans la commande
// }