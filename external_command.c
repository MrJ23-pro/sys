#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include "external_command.h"
#include "internal_command.h"


int commande_externe(char **ref)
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
        exit_shell(EXIT_FAILURE,ref); 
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
