#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <string.h>
#include <limits.h> //pour PATH_MAX
#include <errno.h>
#include <libgen.h>
#include <readline/readline.h>
#include <readline/history.h>
#define BUFFER_SIZE 100

int mon_pwd()
{
    char path[PATH_MAX];

    
    if (getcwd(path, sizeof(path)) == NULL)
    {
        
        return -1;
    }

    if (write(1, path, strlen(path)) < 0)
    {
        return -1;
    }


    if (write(1, "\n", 1) < 0)
    {
        return -1;
    }

    return 0;
}
int exit_shell(int val)
{
    exit(val);
}

int ftype(char **ref)
{
    if (ref[2]!=NULL){
        printf("Trop d'arguments");
        return -1;
    }
    if (ref[1]==NULL){
        printf("Pas d'arguments");
    }
    struct stat st;
    if (stat(ref[1], &st) != 0)
    {
        write(STDOUT_FILENO, "La référence n'existe pas\n", 29);
        return -1;
    }

    if (S_ISREG(st.st_mode))
    {
        write(STDOUT_FILENO, "fichier régulier\n", 19);
    }
    else if (S_ISDIR(st.st_mode))
    {
        write(STDOUT_FILENO, "répertoire\n", 13);
    }
    else if (S_ISLNK(st.st_mode))
    {
        write(STDOUT_FILENO, "lien symbolique\n", 17);
    }
    else if (S_ISFIFO(st.st_mode))
    {
        write(STDOUT_FILENO, "tube\n", 6);
    }
    else if (S_ISSOCK(st.st_mode))
    {
        write(STDOUT_FILENO, "socket\n", 8);
    }
    else if (S_ISCHR(st.st_mode))
    {
        write(STDOUT_FILENO, "character device\n", 18);
    }
    else if (S_ISBLK(st.st_mode))
    {
        write(STDOUT_FILENO, "block device\n", 14);
    }
    else
    {
        write(STDOUT_FILENO, "inconnue\n", 10);
    }
    return 0;
}



int mon_cd(char **arguments)
{

    if (arguments[2]!=NULL){
        printf("Trop d'arguments \n");
        return -1;
    }
      if (arguments[1] == NULL)
    {
        char *home = getenv("HOME");
        if (home == NULL)
        {
         
            return -1;
        }
        if (chdir(home) < 0)
        {

            return -1;
        }
        return 0;
    }

    if (strcmp(arguments[1], "-") == 0)
    {
        if (chdir("..") < 0)
        {

            return -1;
        }
        return 0;
    }


    struct stat st;
    if (stat(arguments[1], &st) != 0)
    {

        return -1;
    }


    if (!S_ISDIR(st.st_mode))
    {
        return -1;
    }

    
    if (chdir(arguments[1]) < 0)
    {
        perror("cd");
        return -1;
    }

    return 0;
}

int commande_externe(char *ref, char *commande)
{
    pid_t pid = fork();
    if (pid < 0)
    {
        return -1;
    }
    if (pid == 0)
    {
        char *argv[BUFFER_SIZE];
        argv[0] = commande;
        char *espacement = strtok(ref, " ");
        int i = 1;
        while (espacement != NULL)
        {
            argv[i++] = espacement;
            espacement = strtok(NULL, " ");
        }
        argv[i] = NULL;
        execvp(argv[0], argv);
        exit(EXIT_FAILURE);
    }
    else
    {
        wait(NULL);
    }
    return 0;
}

int commande_externebis(char **ref)
{
    pid_t pid = fork();
    if (pid < 0) {
        return -1;
    }

    if (pid == 0) {
        char *argv[BUFFER_SIZE];
        argv[0] = ref[0];

        int i = 1;
        while (ref[i] != NULL) {
            argv[i++] = ref[i];
        }
        argv[i] = NULL;  

       
        execvp(argv[0], argv);
        return -1;
    } else {
        wait(NULL);  
    }
    return 0;
}
// int my_for(char *ref, char *commande)
// {
//     if (ref == NULL || commande == NULL)
//     {
//         fprintf(stderr, "Répertoire ou commande non spécifiés.\n");
//         return -1;
//     }

//     char options[BUFFER_SIZE] = "";   
//     char *paths[PATH_MAX];             
//     char *token;
//     int i = 0;

   
//     char ref_copy[BUFFER_SIZE];
//     strncpy(ref_copy, ref, BUFFER_SIZE - 1);
//     ref_copy[BUFFER_SIZE - 1] = '\0';

//     token = strtok(ref_copy, " ");  

//     while (token != NULL)
//     {
//         if (token[0] == '-')
//         {
//             if (strlen(options) + strlen(token) < BUFFER_SIZE - 1)
//             {
//                 strcat(options, token);
//                 strcat(options, " ");
//             }
//             else
//             {
//                 fprintf(stderr, "Options trop longues.\n");
//                 return -1;
//             }
//         }
//         else
//         {
//             if (i < PATH_MAX)
//             {
//                 paths[i++] = token;    // Ajouter un chemin dans le tableau paths
//             }
//             else
//             {
//                 fprintf(stderr, "Trop de chemins spécifiés.\n");
//                 return -1;
//             }
//         }
//         token = strtok(NULL, " ");   // Passer à la prochaine partie de la chaîne
//     }


//     printf("Options : %s\n", options);
//     printf("Chemins :\n");
//     for (int j = 0; j < i; j++)
//     {
//         printf("%s\n", paths[j]);
//     }

//     for (int s=0;s<i;s++){

//     DIR *dirp;
//     struct dirent *entry;
//     char path[PATH_MAX];

//     dirp = opendir(paths[s]);

//     if (dirp == NULL)
//     {
//         fprintf(stderr, " %s : %s\n", paths[s], strerror(errno));
//         break;



//     }

//     while ((entry = readdir(dirp)) != NULL)
//     {
//         if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
//         {
//             if (snprintf(path, sizeof(path), "%s/%s", paths[s], entry->d_name) >= PATH_MAX)
//             {
//                 fprintf(stderr, "Chemin trop long : %s/%s\n", paths[s], entry->d_name);
//                 continue;
//             }
//               char commande_path[BUFFER_SIZE];
//                 snprintf(commande_path, sizeof(commande_path), "%s %s", options, path);
//             if (commande_externe(commande_path, commande) == -1)
//             {
//                 printf(" erreur  \n");
//             }
//         }
//     }

//     closedir(dirp);
//     }
//     return 0;
    
// }
   

    int my_for(char *ref_avec_option,char *ref,char *commande) {

     if (ref == NULL || commande == NULL) {
        return -1;
    }
    
    DIR *dirp;
    struct dirent *entry;
    char path[PATH_MAX];
    
   

    dirp = opendir(ref);

    if (dirp == NULL) {
        return -1;
    }

    while ((entry = readdir(dirp)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
               if (snprintf(path, sizeof(path), "%s/%s", ref_avec_option, entry->d_name) >= PATH_MAX) {
                fprintf(stderr, "Chemin trop long : %s/%s\n", ref_avec_option, entry->d_name);
                continue;  
            }
            if (commande_externe(path,commande)==-1){
                printf(" erreur  \n");
            }            
        }
       
    }

    closedir(dirp);  

    return 0;
}

char **parse_command(char *command) {
    int buffer_size = BUFFER_SIZE; 
    int index = 0;
    char **tokens = malloc(buffer_size * sizeof(char *));
    char *token;

    if (!tokens) {
        exit(EXIT_FAILURE);
    }

    token = strtok(command, " ");
    while (token != NULL) {
        tokens[index++] = token;

    
        if (index >= buffer_size) {
            buffer_size *= 2;
            tokens = realloc(tokens, buffer_size * sizeof(char *));
            if (!tokens) {
                exit(EXIT_FAILURE);
            }
        }

        token = strtok(NULL, " ");
    }
    tokens[index] = NULL; 

    return tokens;
}

    



int main()
{
    char *commande;
    int result = 0;

   // result = my_for("-l -s ../*", "ls");

    while (1)
    {
        commande = readline("\nfsh(JK)> ");
        if (commande == NULL)
        {
            exit_shell(result);
        }

        if (*commande != '\0') // Ajout à l'historique si commande non vide
        {
            add_history(commande);
        }

        // Découper la commande et ses arguments

        char **argumentstest = parse_command(commande);
        char *token = strtok(commande, " ");
        // int argc = 0; // Compteur d'arguments

        // Compter le nombre d'arguments
        // while (token != NULL)
        // {
        //     argc++;
        //     token = strtok(NULL, " ");
        // }

        //printf("Nombre d'arguments : %d\n", argc);  // Affichage du nombre d'arguments

        // Reprendre la première partie de la commande après avoir compté les arguments
        //token = strtok(commande, " ");
        char *arguments = strtok(NULL, "");

        if (strcmp(argumentstest[0], "pwd") == 0)
        {
            result = mon_pwd(NULL);
        }
        else if (strcmp(argumentstest[0], "cd") == 0)
        {
            result = mon_cd(argumentstest);
        }
        else if (strcmp(token, "exit") == 0)
        {
            free(commande);
            exit_shell(result);
        }
        else if (strcmp(argumentstest[0], "ftype") == 0)
        {   

            result = ftype(argumentstest);
        }
        else if (commande_externebis(argumentstest)!=-1)
        {
            result = 0;
        }
        else
        {
            write(STDOUT_FILENO, "commande non reconnue\n", 23);
        }

        free(argumentstest);

        free(commande);
    }

    return 0;
}