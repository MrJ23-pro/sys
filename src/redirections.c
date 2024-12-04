#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include "redirection.h"
#include <errno.h>

// int out_redirection(char *output){
//     int fd=open(output,O_CREAT|O_WRONLY|O_EXCL,0644);
//     if (fd<0){

//         if (errno==EEXIST){
//             perror("open");
//             return 1;
//         }
//         perror("open");
//         return 1;
//     }
//     if (dup2(fd,1)<0){
//         perror("dup2");
//         return 1;
//     }
//     close(fd);
//     return 0;

// }
// int fout_redirection(char *foutput){
//     int fd=open(foutput,O_CREAT|O_WRONLY|O_TRUNC,0644);
//     if (fd<0){
//         perror("open");
//         return 1;
//     }
//     if (dup2(fd,1)<0){
//         perror("dup2");
//         return 1;
//     }
//     close(fd);
// }
// int input_redirection(char *input){
//     int fd=open(input,O_RDONLY);
//     if (fd<0){
//         perror("open");
//         return 1;
//     }
//     if (dup2(fd,0)<0){
//         perror("dup2");
//         return 1;
//     }
//     close(fd);
//     return 0;

// }
// int append_redirection(char *append){
//     int fd=open(append,O_CREAT|O_WRONLY|O_APPEND,0644);
//     if (fd<0){
//         perror("open");
//         return 1;
//     }
//     if (dup2(fd,1)<0){
//         perror("dup2");
//         return 1;
//     }
//     close(fd);
//     return 0;

// }
// int error_out_redirection(char *error){
//     int fd=open(error,O_CREAT|O_WRONLY|O_EXCL,0644);
//     if (fd<0){
//         if (errno==EEXIST){
//             perror("open");
//             return 1;
//         }
//         perror("open");
//         return 1;
//     }
//     if (dup2(fd,2)<0){
//         perror("dup2");
//         return 1;
//     }
//     close(fd);
//     return 0;

// }
// int error_fout_redirection(char *ferror){
//     int fd=open(ferror,O_CREAT|O_WRONLY|O_TRUNC,0644);
//     if (fd<0){
//         perror("open");
//         return 1;
//     }
//     if (dup2(fd,2)<0){
//         perror("dup2");
//         return 1;
//     }
//     close(fd);
//     return 0;

// }
// int error_append_redirection(char *error_append){
//     int fd=open(error_append,O_CREAT|O_WRONLY|O_APPEND,0644);
//     if (fd<0){
//         perror("open");
//         return 1;
//     }
//     if (dup2(fd,2)<0){
//         perror("dup2");
//         return 1;
//     }
//     close(fd);
//     return 0;

// }
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

int all_redirection(char *symb, char *file)
{
    int fd;
    int flags;
    int sortie;

    switch (symb[0])
    {
        case '<':
            fd = open(file, O_RDONLY);
            sortie = STDIN_FILENO;
            break;
        case '>':
            if (symb[1] == '>')
            {
                flags = O_CREAT | O_WRONLY | O_APPEND;
                sortie = STDOUT_FILENO;
            }
            else
            {
                flags = O_CREAT | O_WRONLY | O_EXCL;
                sortie = STDOUT_FILENO;
            }

            fd = open(file, flags, 0644);
            if (fd < 0 && errno == EEXIST)
            {
                perror("open");
                return 1;
            }
            break;
        case '2':
            if (symb[1] == '>')
            {
                if (symb[2] == '>')
                {
                    flags = O_CREAT | O_WRONLY | O_APPEND;
                }
                else
                {
                    flags = O_CREAT | O_WRONLY | O_TRUNC;
                }
                sortie = STDERR_FILENO;
                fd = open(file, flags, 0644);
            }
            else
            {
                fprintf(stderr, "Opérateur de redirection inconnu: %s\n", symb);
                return 1;
            }
            break;
        default:
            fprintf(stderr, "Opérateur de redirection inconnu: %s\n", symb);
            return 1;
    }

    if (fd < 0)
    {
        perror("open");
        return 1;
    }

    if (dup2(fd, sortie) < 0)
    {
        perror("dup2");
        close(fd);
        return 1;
    }

    close(fd);
    return 0;
}