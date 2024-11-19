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
    if (ref[2] != NULL)
    {
        printf("Trop d'arguments");
        return -1;
    }
    if (ref[1] == NULL)
    {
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

    if (arguments[2] != NULL)
    {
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
        printf("cd\n");
        return -1;
    }

    return 0;
}

int commande_externebis(char **ref)
{
    pid_t pid = fork();
    if (pid < 0)
    {
        return -1;
    }

    if (pid == 0)
    {
        char *argv[BUFFER_SIZE];
        argv[0] = ref[0];

        int i = 1;
        while (ref[i] != NULL)
        {
            argv[i++] = ref[i];
        }
        argv[i] = NULL;

        execvp(argv[0], argv);
        return -1;
    }
    else
    {
        wait(NULL);
    }
    return 0;
}


int my_for(char **arguments, size_t taille)
{
    if (taille < 6)
    {
        printf("Erreur : arguments insuffisants\n");
        return -1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[4], "{") != 0 || strcmp(arguments[taille - 1], "}") != 0)
    {
        printf("Erreur : syntaxe invalide\n");
        return -1;
    }

    char **tableau = malloc(BUFFER_SIZE * sizeof(char *));
    if (tableau == NULL)
    {
        printf("Erreur d'allocation mémoire pour tableau\n");
        return -1;
    }


    tableau[0] = arguments[5];
    int j = 1;

    for (size_t i = 6; i < taille - 1; i++)
    {
        tableau[j++] = arguments[i];
    }

    DIR *dirp = opendir(arguments[3]);
    if (dirp == NULL)
    {
        printf("Erreur lors de l'ouverture du répertoire\n");
        free(tableau); 
        return -1;
    }

    struct dirent *entry;
    char path[PATH_MAX];

    while ((entry = readdir(dirp)) != NULL)
    {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
        {
            if (snprintf(path, sizeof(path), "%s/%s", arguments[3], entry->d_name) >= PATH_MAX)
            {
                fprintf(stderr, "Chemin trop long : %s/%s\n", arguments[3], entry->d_name);
                continue;
            }

 
            char *dynamic_path = strdup(path);
            if (dynamic_path == NULL)
            {
                printf("Erreur d'allocation mémoire pour chemin\n");
                continue;
            }

            tableau[j] = dynamic_path;
            if (commande_externebis(tableau) == -1)
            {
                printf("Erreur lors de l'exécution de la commande pour : %s\n", dynamic_path);
            }

   
            free(dynamic_path);
        }
    }

    // Libérer les ressources
    free(tableau);
    closedir(dirp);

    return 0;
}


char **parse_command(char *command, size_t *taille)
{
    int buffer_size = BUFFER_SIZE;
    int index = 0;
    char **tokens = malloc(buffer_size * sizeof(char *));
    char *token;

    if (!tokens)
    {
        printf("Erreur d'allocation initiale\n");
        return -1;
    }

    token = strtok(command, " ");
    while (token != NULL)
    {
        tokens[index++] = token;

        // Vérification si la taille allouée est insuffisante
        if (index >= buffer_size)
        {
            buffer_size *= 2;
            char **temp = realloc(tokens, buffer_size * sizeof(char *));
            if (!temp)
            {
                free(tokens);
                printf("Erreur de réallocation\n");
                return -1;
            }
            tokens = temp;
        }

        token = strtok(NULL, " ");
    }

    tokens[index] = NULL;
    *taille = index;    

    return tokens;
}


int main()
{
    char *commande;
    int result = 0;
    size_t taille = 0;
    

    // result = my_for("-l -s ../*", "ls");

    while (1)
    {
       // rl_outstream=stderr;
        commande = readline("\nfsh(JK)> ");
        
        if (commande == NULL)
        {
            printf("commandevide\n");
             abort();
            free(commande);
            rl_clear_history();
            //exit_shell(result);
           
        }

        if (*commande != '\0') // Ajout à l'historique si commande non vide
        {
            add_history(commande);
        }
        if (*commande == '\0') { // Commande vide
         free(commande);
            continue;
        }

        char **argumentstest = parse_command(commande, &taille);
        char *token = strtok(commande, " ");
     
        char *arguments = strtok(NULL, "");

        if (strcmp(argumentstest[0], "pwd") == 0)
        {
            result = mon_pwd(NULL);
        }
        else if (strcmp(argumentstest[0], "cd") == 0)
        {
            result = mon_cd(argumentstest);
        }
        else if (strcmp(argumentstest[0], "exit") == 0)
        {

            free(argumentstest);
            free(commande);
            rl_clear_history();
            exit_shell(result);
        }
        else if (strcmp(argumentstest[0], "ftype") == 0)
        {

            result = ftype(argumentstest);
        }
        else if (strcmp(argumentstest[0], "for") == 0)
        {
            result = my_for(argumentstest, taille);
        }
        else if (commande_externebis(argumentstest) != -1)
        {
            result = 0;
        }

        else
        {
            //write(STDOUT_FILENO, "commande non reconnue\n", 23);
            printf("commande non reconnue\n");
            printf("%s \n",commande);
        }

        free(argumentstest);
        
        free(commande);
        
    }
  

    return 0;
}