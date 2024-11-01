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
int mon_pwd(char *current_path)
{
    int result=0;
    char *rep = NULL;
    char *path = strdup(current_path);
    char *dirs[PATH_MAX];
    int count_dirs = 0;
    if (path == NULL)
    {
        result=1;
        return result;
    }

    while (1)
    {
        rep = nom_rep_courant(path);
        if (rep == NULL)
        {
            result=1;
            break;
        }
        if (count_dirs >= PATH_MAX)
        {
            result=1;

            free(rep);
            break;
        }
        else
        {
            dirs[count_dirs++] = rep;
        }
        
        char new_path[PATH_MAX];
        snprintf(new_path, PATH_MAX, "%s/..", path);
        free(path);
        path = strdup(new_path);

        if (path == NULL)
        {
            result=1;
            free(rep);
            break;
        }
    }

    for (int i = count_dirs - 1; i >= 0; i--)
    {
          write(STDOUT_FILENO, "/", 1); 
        write(STDOUT_FILENO, dirs[i], strlen(dirs[i])); 
        free(dirs[i]);
    }
    write(STDOUT_FILENO , "\n",1);
    free(path);
    return result;
}





int mon_cd(char *ref) {
    struct stat st;

    if (ref == NULL) {
        return -1;
    }
    if (strcmp(ref, "-") == 0) {
        if (chdir("..") < 0) {
         
            return -1;
        }
        return 0;
    }
    if (strcmp(ref, "") == 0) {
        char *home = getenv("HOME");
        if (home == NULL) {
            return -1;
        }
        if (chdir(home) < 0) {

            return -1;
        }
        return 0;
    }

    if (stat(ref, &st) != 0) {
        return -1;
    }

    if (!S_ISDIR(st.st_mode)) {
        return -1;
    }

    if (chdir(ref) < 0) {
        return -1;
    }

    return 0;
}

int main()
{
    char commande[100];

    ssize_t reader;

    while(1){
        write(STDOUT_FILENO, "fsh(JK)>", 8);
        fflush(stdout);

        reader=read(STDIN_FILENO,commande,BUFFER_SIZE-1);
        if (reader<=0){
            perror("erreur");
        }
        commande[reader-1]='\0';

        if (strcmp(commande,"pwd")==0){
             char *current_path = ".";
    
            int result=mon_pwd(current_path);;
           
        }
        if (strncmp(commande,"cd",2)==0){
            char *ref = commande +3;
            int result=mon_cd(ref);
        }
    

        

    }



   
    return 0;
}
