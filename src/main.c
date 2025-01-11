#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <signal.h>

#include "external_command.h"
#include "iterative_command.h"
#include "internal_command.h"
#include "shell.h"
#include "redirection.h"
#include "pipelines.h"
#include "commande_struct.h"
#include "ifcommande.h"

extern int val_retour_redirection; // Variable pour stocker le resultat de la redirection

// Variable globale pour indiquer si une commande a été interrompue par un signal
volatile sig_atomic_t command_interrupted = 0;
volatile sig_atomic_t sigint_received = 0;
volatile sig_atomic_t sigterm_received = 0;
volatile sig_atomic_t sigint_structured = 0; // Indique si SIGINT a été reçu pour une commande structurée


// Gestionnaire pour SIGINT
void handle_sigint(int sig) {
    sigint_received = 1;
    sigint_structured = 1; // Indique qu'une commande structurée doit être stoppée
}

// Gestionnaire pour SIGTERM
void handle_sigterm(int sig) {
    sigterm_received = 1;
}




int main()
{
    char prompt[1080]; // Initialise le prompt
    char cwd[1024];    // Initialise le cwd
    char *commande;    // Initialise la commande
    int result = 0;    // Initialise le résultat
    size_t taille = 0; // Initialise la taille
    int sig_received = 0; // Pour savoir si un signal a été reçu


 
    
    // Capturer SIGINT pour les commandes structurées
     struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    // Gestion de SIGINT (capté tout le temps)
    sa.sa_handler = handle_sigint;
    if (sigaction(SIGINT, &sa, NULL) < 0) {
        perror("sigaction(SIGINT)");
        exit(EXIT_FAILURE);
    }

    // Gestion de SIGTERM (ignoré par défaut)
    sa.sa_handler = SIG_IGN;
    if (sigaction(SIGTERM, &sa, NULL) < 0) {
        perror("sigaction(SIGTERM)");
        exit(EXIT_FAILURE);
    }

    // Boucle infinie pour le prompt
    while (1)
    {
      
        
        

        if (getcwd(cwd, sizeof(cwd)) == NULL) // Récupere chemin du dossier courant et on le met dans cwd -> si erreur on break
        {
            perror("getcwd() error");
            break;
        }
          if (command_interrupted || sigint_structured) {
        construire_prompt(prompt, sizeof(prompt), result, cwd); // Prompt avec [SIG]
    } else {
        construire_prompt(prompt, sizeof(prompt), result, cwd); // Prompt normal
    }

        // Construire le prompt avec [SIG] si nécessaire
        
           
      

        rl_outstream = stderr;       // On redirige les erreurs vers stderr
        commande = readline(prompt); // On lit la commande

        if (commande == NULL) // Si commande est vide(Ctrl D) on sort du shell
        {
        
            exit_shell(result, NULL, 0);
        }

        if (*commande != '\0') // Si commande n'est pas vide on l'ajoute à l'historique
        {
            add_history(commande); // Ajoute la commande à l'historique
        }
        if (*commande == '\0') // Si commande est vide on continue
        {
            free(commande); // On libère la mémoire
            continue;
        }
        int old_in = dup(0);
        int old_out = dup(1); // On duplique la sortie standard
        int old_err = dup(2); // On duplique la sortie d'erreur
                              // printf("0-je rentre dans while\n");
        val_retour_redirection = 0;
        char **argumentstest = parse_command(commande, &taille); // On parse la commande
            sa.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa, NULL);
    sa.sa_handler = handle_sigterm;
    sigaction(SIGTERM, &sa, NULL);

        // On vérifie si la commande contient une redirection ou non
        if (val_retour_redirection != 1)
        {
            result = execute_command(argumentstest, taille);
        }
        else
        {
            result = 1;
        }
    sa.sa_handler = SIG_IGN;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);


        if (sigint_received){
            sigint_received = 0;
        }
        if (sigterm_received){
            sigterm_received = 0;
        }
         if (sigint_structured) {
        sigint_structured = 0; // Réinitialiser la variable pour la prochaine commande
        command_interrupted = 1; // Indiquer que le prochain prompt doit afficher [SIG]
        free(argumentstest); // On libère la mémoire
        free(commande);
        continue;
    }
        if (result==0){
            command_interrupted = 0;
        }
        free(argumentstest); // On libère la mémoire
        dup2(old_in, 0);
        dup2(old_out, 1); // On redirige la sortie standard
        dup2(old_err, 2); // On redirige la sortie d'erreur

        close(old_out); // On ferme la sortie standard
        close(old_err); // On ferme la sortie d'erreur

        free(commande); // On libère la mémoire
    }

    return 0;
}