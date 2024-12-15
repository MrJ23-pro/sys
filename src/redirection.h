#ifndef REDIRECTION_H
#define REDIRECTION_H


int out_redirection(char *output);
int fout_redirection(char *foutput);
int input_redirection(char *input);
int append_redirection(char *append);
int error_out_redirection(char *error);
int error_fout_redirection(char *ferror);
int error_append_redirection(char *error_append);
int all_redirection(char *symb, char *file);
int redirections(char **arguments, size_t taille);

#endif
