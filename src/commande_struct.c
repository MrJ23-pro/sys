#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "external_command.h"
#include "commande_struct.h"
#include "shell.h"

// Fonction pour exécuter une séquence de commandes
int execute_sequence(char **cmd)
{
    int result = 0;
    int current_cmd = 0; // Commande courante

    while (cmd[current_cmd] != NULL)
    {
        // Si la commande est un 'for', traiter tout le bloc jusqu'à '}'
        if (strcmp(cmd[current_cmd], "for") == 0 && check_semicolon_after_for(cmd) == 1)
        {
            // Construction de la commande complète
            char *args[BUFFER_SIZE];
            int arg_index = 0;
            int brace_count = 0;

            do
            {
                // Ajout des arguments à la commande
                args[arg_index++] = cmd[current_cmd];

                // Compte le nombre d'accolades ouvrantes et fermantes
                if (strcmp(cmd[current_cmd], "{") == 0)
                {
                    brace_count++;
                }
                else if (strcmp(cmd[current_cmd], "}") == 0)
                {
                    brace_count--;
                }

                current_cmd++;

                // Verifie si l'accolade fermante est manquante
                if (brace_count < 0)
                {
                    perror("Erreur : accolades non équilibrées dans la commande 'for'.\n");
                    return 1;
                }

            }
            // Tant que la commande n'est pas terminée
            while (cmd[current_cmd] != NULL && (brace_count > 0 || strcmp(cmd[current_cmd], "}") != 0));

            // Vérifier si l'accolade fermante est manquante
            if (brace_count != 0)
            {
                perror("Erreur : accolades non équilibrées dans la commande 'for'.\n");
                return 1;
            }
            // Terminer les arguments par NULL
            args[arg_index] = NULL;
            // Appeler la fonction execute_command pour exécuter le bloc complet
            result = execute_command(args, arg_index);

            // Si on reçoit SIGINT, on arrête la séquence
            extern volatile sig_atomic_t sigint_structured;
            if (sigint_structured)
            {
                return result;
            }

            if (result != 0)
            {
                return result;
            }
        }
        else
        {
            // Construire la commande actuelle jusqu'au prochain ';'
            char *args[BUFFER_SIZE];
            int arg_index = 0;

            // Ajouter les arguments à la commande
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
            // for (int i = 0; i < arg_index; i++)
            // {
            //     printf("arguments %s\n", args[i]);
            // }
            result = execute_command(args, arg_index);

            // Si on reçoit SIGINT, on arrête la séquence
            extern volatile sig_atomic_t sigint_structured;
            if (sigint_structured)
            {
                return result;
            }
        }
    }

    return result;
}

int check_semicolon_after_for(char **cmd)
{
    int current_cmd = 0; // Current command position
    int brace_count = 0; // Brace counter to track { and }

    // Loop through the command tokens
    while (cmd[current_cmd] != NULL)
    {
        // If a 'for' command is found, check the braces
        if (strcmp(cmd[current_cmd], "for") == 0)
        {
            // Process the entire 'for' loop until we find the closing brace '}'
            current_cmd++; // Move past "for"
            while (cmd[current_cmd] != NULL)
            {
                if (strcmp(cmd[current_cmd], "{") == 0)
                {
                    brace_count++; // Count opening braces
                }
                else if (strcmp(cmd[current_cmd], "}") == 0)
                {
                    brace_count--; // Count closing braces
                }

                // If we've found a closing brace, check for semicolon
                if (brace_count == 0 && strcmp(cmd[current_cmd], "}") == 0)
                {
                    // Move to the next token and check for semicolon
                    current_cmd++;
                    if (cmd[current_cmd] != NULL && strcmp(cmd[current_cmd], ";") == 0)
                    {
                        return 0; // Semicolon found after '}'
                    }
                    else
                    {
                        return 1; // No semicolon after '}'
                    }
                }

                current_cmd++;
            }

            // If braces aren't balanced
            if (brace_count != 0)
            {
                perror("Error: Unmatched braces in 'for' command.\n");
                return 1;
            }
        }

        current_cmd++;
    }

    // Return 1 if no 'for' command was found
    return 1;
}
