# ** Nom du projet **
NAME = fsh

# ** Compilateur et options **
CC = gcc
CFLAGS = 
LDFLAGS = -lreadline

# ** Nom de l'exécutable et source **
SRC = fsh.c
EXEC = $(NAME)

# ** Règle par défaut (compilation, lien et exécution) **
all: $(EXEC)
	./$(EXEC)

# ** Compilation de l'exécutable directement à partir du fichier source **
$(EXEC): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(EXEC) $(LDFLAGS)

# ** Nettoyage de l'exécutable **
clean:
	rm -f $(EXEC)

# ** Recompilation complète **
re: clean all

# ** Exécution du programme **
run: $(EXEC)
	./$(EXEC)

# ** Règles spéciales **
.PHONY: all clean re run
