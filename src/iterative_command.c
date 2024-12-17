#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <limits.h>
#include "external_command.h"
#include "internal_command.h"
#include "shell.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>
#include "commande_struct.h"
#include "options_for.h"



// Vérifie si les arguments sont corrects
int verif_arguments(char **arguments, size_t taille)
{
    if (taille < 8) // 8 car il faut au moins 8 arguments pour la commande for->Erreur
    {
        printf("erreur ici\n");
        perror("taille");
        return 1;
    }
    size_t index = verif_option(arguments);
    if (strcmp(arguments[2], "in") == 0 && strcmp(arguments[4], "{") == 0 && strcmp(arguments[taille - 1], "}") == 0) // Si les arguments ne sont pas corrects->Erreur
    {
        return 5;
    }

    else if (strcmp(arguments[2], "in") == 0 && strcmp(arguments[index], "{") == 0 && strcmp(arguments[taille - 1], "}") == 0)
    {
        index = index + 1;
        return index;
    }
    else
    {
        return 1;
    }
}

// Récupère les options de la commande
char **recuperation_option(char **arguments, size_t taille, size_t *index, int indexArgument)
{
    char **tableau = malloc(BUFFER_SIZE * sizeof(char *)); // Allocation mémoire pour le tableau
    if (tableau == NULL)                                   // Erreur d'allocation mémoire
    {
        perror("tableau NULL");
        return NULL;
    }
    if (contains_pointVirgule(arguments, taille) == 2)
    {
        return NULL;
    }
    else
    {
        tableau[0] = arguments[indexArgument]; // On récupère la commande
        size_t j = 1;
        int k = indexArgument + 1;
        for (size_t i = k; i < taille - 2; i++) // On récupère les options
        {
            tableau[j++] = arguments[i];
        }
        *index = j;     // On met à jour l'index
        return tableau; // On retourne le tableau
    }
}
// Fonction qui exécute la commande for

int my_for (char **arguments , size_t taille ){

    int result = 0;
    if (taille == 0 || arguments[0] == NULL) // Si il n'y a pas de commande->Erreur
    {
        perror("Erreur : aucune commande spécifiée.\n");
        return 1;
    }

    AllOptions option = get_option(arguments[4]); // Sinon ecuperer le type de la commande
    // Switch pour executer la bonne commande
    switch (option)
    {
    case r:
       // return mon_r(arguments, taille);
       result= mon_A(arguments, taille);

  
        break;
    case A:

        result= mon_A(arguments, taille);
    
        break;
    case e:
        //return mon_e(arguments, taille);
       
        break;
    case t:
        //return mon_t(arguments, taille);
        
        break;
    case p:
       // return mon_p(arguments, taille);
   
        break;
    case s_o:

        result= sans_opt(arguments, taille);
        break;

    default:
    result=1;
        break;
    }

    return result;
    


}
    

