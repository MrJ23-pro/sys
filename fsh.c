#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <dirent.h>
#include <string.h>
#include <limits.h> //pour PATH_MAX
#include <errno.h>
#include <libgen.h>
#include <readline/readline.h>
#include <readline/history.h>
#define BUFFER_SIZE 100

#define ANSI_GREEN "\001\033[32m\002"
#define ANSI_RED "\001\033[91m\002"
#define ANSI_BLUE "\001\033[34m\002"
#define ANSI_CYAN "\001\033[36m\002"
#define ANSI_RESET "\001\033[00m\002"

int mon_pwd()
{
    char path[PATH_MAX];

    if (getcwd(path, sizeof(path)) == NULL)
    {
        perror("getcwd");
        return 1;
    }

    if (write(1, path, strlen(path)) < 0)
    {
        perror("write");
        return 1;
    }

    if (write(1, "\n", 1) < 0)
    {
        perror("write");
        return 1;
    }

    return 0;
}
void exit_shell(int result,char **arguments )
{
    int exit_value = result; // Valeur par défaut

    // Si arguments est NULL, utiliser simplement la valeur par défaut
    if (arguments != NULL && arguments[1] != NULL)
    {
        char *endptr;
        long value = strtol(arguments[1], &endptr, 10); // Convertit l'argument en entier
        if (*endptr == '\0') // Vérifie si la conversion est valide (pas de caractères restants)
        {
            exit_value = (int)value; // Assigne la valeur convertie
        }
        else
        {
            printf("Argument invalide pour 'exit': %s\n", arguments[1]);
        }
    }

    // Libérer les arguments si nécessaires
    if (arguments != NULL)
    {
        free(arguments);
    }

    clear_history(); // Nettoyer l'historique
    exit(exit_value); // Quitter avec le code approprié
}

int ftype(char **ref,size_t taille)
{
    if (taille>2){
        printf("Trop d'arguments\n");
        return 1;
    }
    if (ref[1] == NULL)
    {
        printf("Pas d'arguments\n");
        return 1;
    }
    struct stat st;
    if (lstat(ref[1], &st) != 0)
    {
        perror("ftype");
        return 1;
    }

    if (S_ISREG(st.st_mode))
    {
        if (write(STDOUT_FILENO, "regular file\n", 13)<0){
            return 1;
        }
    }
    else if (S_ISDIR(st.st_mode))
    {
        if(write(STDOUT_FILENO, "directory\n", 10)<0){
            return 1;
        }
      
    }
    else if (S_ISLNK(st.st_mode))
    {
       if ( write(STDOUT_FILENO, "symbolic link\n", 14)<0){
        return 1;
       }
    }
    else if (S_ISFIFO(st.st_mode))
    {
        if (write(STDOUT_FILENO, "named pipe\n", 11)<0){
        return 1;}
    }
    else
    {
       if ( write(STDOUT_FILENO, "other\n", 6)<0){
        return 1;
        }
    }
    return 0;
}

int mon_cd(char **arguments) {
    char cwd[PATH_MAX]; 

    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        perror("getcwd");
        return 1;
    }

    if (arguments[1] == NULL) {
        char *home = getenv("HOME");
        if (home == NULL) {
            return 1;
        }

        
        setenv("OLDPWD", cwd, 1);

        if (chdir(home) < 0) {
            perror("chdir");
            return 1;
        }
        return 0;
    }

    if (strcmp(arguments[1], "-") == 0) {
        char *oldpwd = getenv("OLDPWD");
        if (oldpwd == NULL) {
            return 1;
        }

        if (chdir(oldpwd) < 0) {
            perror("chdir");
            return 1;
        }

        
        setenv("OLDPWD", cwd, 1);
        return 0;
    }

    
    struct stat st;
    if (stat(arguments[1], &st) != 0 || !S_ISDIR(st.st_mode)) {
        perror("stat");
        return 1;
    }

    setenv("OLDPWD", cwd, 1);

    if (chdir(arguments[1]) < 0) {
        perror("chdir");
        return 1;
    }

    return 0;
}

int commande_externebis(char **ref)
{
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return 1;
    }

    if (pid == 0)
    {
       
        execvp(ref[0], ref);
        perror("execvp");
        exit(EXIT_FAILURE); 
    }
    else
    {
        int status;
        waitpid(pid, &status, 0);

        if (WIFEXITED(status))
        {
            int return_code = WEXITSTATUS(status);
          
    
            return return_code;
        }
        else
        {
  
       
            return 1;
        }
    }
}


int my_for(char **arguments, size_t taille)
{
    if (taille < 8)
    {
        printf("Erreur : arguments insuffisants\n");
        return 1;
    }

    if (strcmp(arguments[2], "in") != 0 || strcmp(arguments[4], "{") != 0 || strcmp(arguments[taille - 1], "}") != 0)
    {
        printf("Erreur : syntaxe invalide\n");
        return 1;
    }

    char **tableau = malloc(BUFFER_SIZE * sizeof(char *));
    if (tableau == NULL)
    {
        printf("Erreur d'allocation mémoire pour tableau\n");
        return 1;
    }

    tableau[0] = arguments[5];
    int j = 1;

    for (size_t i = 6; i < taille - 2; i++)
    {
        tableau[j++] = arguments[i];
    }

    DIR *dirp = opendir(arguments[3]);
    if (dirp == NULL)
    {
        printf("Erreur lors de l'ouverture du répertoire\n");
        free(tableau);
        return 1;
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

            if ((strcmp(tableau[0], "cd")==0)){
                if (mon_cd(tableau) != 0)
                {
    
                    printf("Erreur lors de l'exécution de la commande pour : %s\n", dynamic_path);
                }
            }
            else if ((strcmp(tableau[0], "pwd")==0)){
                
                if (mon_pwd() != 0)
                {
                    printf("Erreur lors de l'exécution de la commande pour : %s\n", dynamic_path);
                }
            }
           
            else if ((strcmp(tableau[0], "ftype")==0)){
            
                ftype(tableau,j);
                
            }
            else  {
             if (commande_externebis(tableau) == 1)
            {
                printf("Erreur lors de l'exécution de la commande pour : %s\n", dynamic_path);
            }

            free(dynamic_path);
        }
            }
    }

   
    free(tableau);
    closedir(dirp);

    return 0;
}

void tronquer_repertoire(const char *cwd, char *output, size_t max_len)
{
    size_t len = strlen(cwd);

    if (len <= max_len)
    {
        snprintf(output, max_len + 1, "%s", cwd);
    }
    else
    {
        snprintf(output, max_len + 1, "...%s", cwd + (len - max_len + 3));
    }
}

void construire_prompt(char *prompt, size_t taille, int last_status, const char *cwd)
{
    char truncated_cwd[31];
    const char *status_color = last_status == 0 ? ANSI_GREEN : ANSI_RED;
    const char *dir_color = ANSI_BLUE;

    // Déterminer le statut à afficher
    char status[10];
    if (last_status == 6.)
    { // a changer quand on fera les signaux
        snprintf(status, sizeof(status), "SIG");
    }
    else
    {
        snprintf(status, sizeof(status), "%d", last_status);
    }
    int visible_path_limit = 30 - (int)(strlen(status) + 4);

    // Tronquer le répertoire si nécessaire
    tronquer_repertoire(cwd, truncated_cwd, visible_path_limit); // Limiter le répertoire à 30 - taille fixe restante

    // Construire le prompt
    snprintf(prompt, taille, "%s[%s]%s%s%s$ ",
             status_color, status,
             dir_color, truncated_cwd,
             ANSI_RESET);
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
        exit(EXIT_FAILURE);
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
                exit(EXIT_FAILURE);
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
    char prompt[1080]; 
    char cwd[1024];
    char *commande;
    int result = 0;
    size_t taille = 0;


    while (1)
    {
        if (getcwd(cwd, sizeof(cwd)) == NULL)
        {
            perror("getcwd() error");
            break;
        }

        // Construire le prompt
        construire_prompt(prompt, sizeof(prompt), result, cwd);

        rl_outstream = stderr;
        commande = readline(prompt);

        if (commande == NULL)
        {
  
            exit_shell(result,NULL);
        }

        if (*commande != '\0') // Ajout à l'historique si commande non vide
        {
            add_history(commande);
        }
        if (*commande == '\0')
        { // Commande vide
            free(commande);
            continue;
        }

        char **argumentstest = parse_command(commande, &taille);
        char *token = strtok(commande, " ");

        char *arguments = strtok(NULL, "");

        if (strcmp(argumentstest[0], "pwd") == 0)
        {
            result = mon_pwd();
        }
        else if (strcmp(argumentstest[0], "cd") == 0)
        {
            result = mon_cd(argumentstest);
        }
        else if (strcmp(argumentstest[0], "exit") == 0)
        {
            
            exit_shell(result,argumentstest);

        }
        else if (strcmp(argumentstest[0], "ftype") == 0)
        {

            result = ftype(argumentstest,taille);
        }
        else if (strcmp(argumentstest[0], "for") == 0)
        {
            result = my_for(argumentstest, taille);
        }
        else
        {
            result = commande_externebis(argumentstest);
        }

        free(argumentstest);

        free(commande);
    }

    return 0;
}