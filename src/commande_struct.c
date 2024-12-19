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
    int result=0;
    int current_cmd = 0; // Commande courante

    while (cmd[current_cmd] != NULL)
    {
        // Si la commande est un 'for', traiter tout le bloc jusqu'à '}'
        if (strcmp(cmd[current_cmd], "for") == 0)
        {
            
            // Construire la commande complète pour 'for'
            char *args[BUFFER_SIZE];
            int arg_index = 0;
            int brace_count = 0;

            do
            {
                args[arg_index++] = cmd[current_cmd];

                // Compter les accolades ouvrantes et fermantes
                if (strcmp(cmd[current_cmd], "{") == 0)
                {
                    brace_count++;
                }
                else if (strcmp(cmd[current_cmd], "}") == 0)
                {
                    brace_count--;
                }

                current_cmd++;

                // Détection des erreurs : manque d'accolades ouvrantes ou fermantes
                if (brace_count < 0)
                {
                    perror("Erreur : accolades non équilibrées dans la commande 'for'.\n");
                    return 1;
                }

            } while (cmd[current_cmd] != NULL && (brace_count > 0 || strcmp(cmd[current_cmd], "}") != 0));

            // Vérifier si l'accolade fermante est manquante
            if (brace_count != 0)
            {
                perror("Erreur : accolades non équilibrées dans la commande 'for'.\n");
                return 1;
            }

            // Terminer les arguments par NULL
            args[arg_index] = NULL;

            // DEBUG : Afficher tous les arguments capturés
            // for (size_t k = 0; args[k] != NULL; k++)
            // {
            //     printf("args[%zu] = %s\n", k, args[k]);
            // }

            // Appeler la fonction execute_command pour exécuter le bloc complet
            
             result = execute_command(args, arg_index);

            // Gérer les erreurs éventuelles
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
            //   for (size_t k = 0; args[k] != NULL; k++)
            // {
            //     printf("args[%zu] = %s\n", k, args[k]);
            // }
            result = execute_command(args, arg_index);
           // printf("%d sssssssssssssss\n", result);

            // Gérer les erreurs éventuelles
            // if (result != 0)
            // {
            //     return result;
            // }
        }
    }

    return result;
}
