# ** Nom du projet **
NAME = fsh

# ** Compilateur et options **
CC = gcc
CFLAGS = 
LDFLAGS = -lreadline

# ** Nom de l'exécutable et source **
SRCS = main.c internal_command.c iterative_command.c external_command.c shell.c
OBJS = $(SRCS:.c=.o)
HEADERS = internal_command.h iterative_command.h external_command.h shell.h
# ** Nom de l'exécutable **
EXEC = $(NAME)

# ** Règle par défaut (compilation, lien et exécution) **
all: $(EXEC)
	./$(EXEC)

# ** Compilation de l'exécutable à partir des fichiers objets **
$(EXEC): $(OBJS)
	$(CC) $(OBJS) -o $(EXEC) $(LDFLAGS)

# ** Compilation des fichiers objets à partir des sources **
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# ** Nettoyage des fichiers objets **
clean:
	rm -f $(OBJS)

# ** Nettoyage complet : objets + exécutable **
fclean: clean
	rm -f $(EXEC)

# ** Recompilation complète **
re: fclean all

# ** Exécution manuelle du programme **
run: $(EXEC)
	./$(EXEC)

# ** Règles spéciales **
.PHONY: all clean fclean re run