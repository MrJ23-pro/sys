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

char *nom_rep_courant(char *target)
{
    struct stat st_target, st_ent;
    DIR *parent = NULL;
    struct dirent *ent;
    char *copie = NULL;

    if (stat(target, &st_target) != 0)
    {
        goto error;
    }
    char target_parent[PATH_MAX];
    if (snprintf(target_parent, PATH_MAX, "%s/..", target) >= PATH_MAX)
    {
        goto error;
    }

    parent = opendir(target_parent);
    if (parent == NULL)
    {
        goto error;
    }

    while (1)
    {
        errno = 0;
        ent = readdir(parent);

        if (ent == NULL)
        {
            if (errno != 0)
            {
                goto error;
            }
            else
            {
                goto error;
            }
        }

        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
        {
            continue;
        }

        char ent_path[PATH_MAX];
        if (snprintf(ent_path, PATH_MAX, "%s/%s", target_parent, ent->d_name) >= PATH_MAX)
        {
            goto error;
        }
        if (lstat(ent_path, &st_ent) != 0)
        {
            goto error;
        }

        if (st_ent.st_ino == st_target.st_ino && st_ent.st_dev == st_target.st_dev)
        {
            break;
        }
    }

    copie = strdup(ent->d_name);

    if (copie == NULL)
    {
        goto error;
    }

    closedir(parent);
    return copie;

error:
    if (parent != NULL)
    {
        closedir(parent);
    }
    if (copie != NULL)
    {
        free(copie);
    }
    return NULL;
}
// int mon_pwd(char *current_path)

// {
//     int result = 0;
//     char *rep = NULL;
//     char *path = strdup(current_path);
//     char *dirs[PATH_MAX];
//     int count_dirs = 0;
//     if (path == NULL)
//     {
//         result = 1;
//         return result;
//     }

//     while (1)
//     {
//         rep = nom_rep_courant(path);
//         if (rep == NULL)
//         {
//             result = 1;
//             break;
//         }
//         if (count_dirs >= PATH_MAX)
//         {
//             result = 1;

//             free(rep);
//             break;
//         }
//         else
//         {
//             dirs[count_dirs++] = rep;
//         }

//         char new_path[PATH_MAX];
//         snprintf(new_path, PATH_MAX, "%s/..", path);
//         free(path);
//         path = strdup(new_path);

//         if (path == NULL)
//         {
//             result = 1;
//             free(rep);
//             break;
//         }
//     }

//     for (int i = count_dirs - 1; i >= 0; i--)
//     {
//         write(STDOUT_FILENO, "/", 1);
//         write(STDOUT_FILENO, dirs[i], strlen(dirs[i]));
//         free(dirs[i]);
//     }
//     write(STDOUT_FILENO, "\n", 1);
//     free(path);
//     return result;
// }

int mon_pwd (char *current){
    char path[PATH_MAX];

    if (getcwd(path,sizeof(path))==NULL){
        goto error;
    }
    if (write(1,path,strlen(path))<0){
        goto error;
    }
    if (write(1,"\n",1)<0){
        goto error;
    }
    return 0;

    error:
    return -1;
}

int exit_shell(int val)
{
    exit(val);
}

int ftype(char *ref)
{
    struct stat st;
    if (stat(ref, &st) != 0)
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

int mon_cd(char *ref)
{
    struct stat st;

    if (ref == NULL)
    {
        goto error;
        // return -1;
    }
    if (strcmp(ref, "-") == 0)
    {
        if (chdir("..") < 0)
        {
            goto error;
           // return -1;
        }
        return 0;
    }
    if (strcmp(ref, "") == 0)
    {
        char *home = getenv("HOME");
        if (home == NULL)
        {
            goto error;
           // return -1;
        }
        if (chdir(home) < 0)
        {
            goto error;
            //return -1;
        }
        return 0;
    }

    if (stat(ref, &st) != 0)
    {
        goto error;
       // return -1;
    }

    if (!S_ISDIR(st.st_mode))
    {
        goto error;
        //return -1;
    }

    if (chdir(ref) < 0)
    {
        goto error;
       // return -1;
    }

    return 0;

    error :
    return -1;
}
int commande_externe(char *ref,char* commande){
    pid_t pid=fork();
    if (pid<0){
        return -1;
    }
    if (pid==0){
        char *argv[BUFFER_SIZE];
        argv[0]=commande;
        char *espacement=strtok(ref," ");
        int i=1;
        while(espacement!=NULL){
            argv[i++]=espacement;
            espacement=strtok(NULL," ");
        }
        argv[i]=NULL;
        execvp(argv[0],argv);
        exit(EXIT_FAILURE);
    }
    else{
        wait(NULL);
    }
    return 0;
}
   

int main()
{
    char *commande;
    int result = 0;
    while (1)
    {
         commande = readline("\nfsh(JK)> ");
        if (commande == NULL)
        {
            exit_shell(result);
        }

        if (*commande != '\0') //<-ajout a l'istroique si commande non vide
        {
            add_history(commande);
        }

        if (strcmp(commande, "pwd") == 0)
        {
            char *current_path = ".";
            result = mon_pwd(current_path);
        }
        else if (strncmp(commande, "cd", 2) == 0)
        {
            char *ref = commande + 3;
            result = mon_cd(ref);
        }
        else if (strcmp(commande, "exit") == 0)
        {
            free(commande);
            exit_shell(result);
        }
        else if (strncmp(commande, "ftype", 5) == 0)
        {
            char *ref = commande + 6;
            result = ftype(ref);
        }
        else if (strncmp(commande, "ls", 2) == 0)
        {
            char *ref = commande + 3;
            result = commande_externe(ref,"ls");
        }
        else if (strncmp(commande, "cat", 3) == 0)
        {
            char *ref = commande + 4;
            result = commande_externe(ref,"cat");
        }
        else if (strncmp(commande, "cp", 2) == 0)
        {
            char *ref = commande + 3;
            result = commande_externe(ref,"cp");
        }
        else if (strncmp(commande, "mv", 2) == 0)
        {
            char *ref = commande + 3;
            result = commande_externe(ref,"mv");
        }
        else if (strncmp(commande, "rm", 2) == 0)
        {
            char *ref = commande + 3;
            result = commande_externe(ref,"rm");
        }
        else if (strncmp(commande, "mkdir", 5) == 0)
        {
            char *ref = commande + 6;
            result = commande_externe(ref,"mkdir");
        }
        else if (strncmp(commande, "rmdir", 5) == 0)
        {
            char *ref = commande + 6;
            result = commande_externe(ref,"rmdir");
        }
        
        else
        {
            write(STDOUT_FILENO, "commande non reconnue\n", 23);
        }

        free(commande);
    }

    return 0;
}