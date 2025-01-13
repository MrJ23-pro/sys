# ** Nom du projet **
NAME = fsh

# ** Répertoires **
SRC_DIR = src
INC_DIR = include
BIN_DIR = bin

# ** Compilateur et options **
CC = gcc
CFLAGS = -I$(INC_DIR)  # Inclure les headers dans include/
LDFLAGS = -lreadline

# ** Fichiers sources, objets et en-têtes **
SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/internal_command.c \
       $(SRC_DIR)/iterative_command.c \
       $(SRC_DIR)/external_command.c \
       $(SRC_DIR)/redirections.c \
       $(SRC_DIR)/pipelines.c \
       $(SRC_DIR)/commande_struct.c \
       $(SRC_DIR)/ifcommande.c \
       $(SRC_DIR)/shell.c 
       

OBJS = $(patsubst $(SRC_DIR)/%.c, $(BIN_DIR)/%.o, $(SRCS))
HEADERS = $(INC_DIR)/internal_command.h \
          $(INC_DIR)/iterative_command.h \
          $(INC_DIR)/external_command.h \
          $(INC_DIR)/redirection.h \
          $(INC_DIR)/pipelines.h \
          $(INC_DIR)/commande_struct.h \
          $(INC_DIR)/ifcommande.h \
          $(INC_DIR)/shell.h 
          

# ** Nom de l'exécutable **
EXEC = $(NAME)

# ** Règle par défaut (compilation, lien et exécution) **
all: $(EXEC)

# ** Création de l'exécutable **
$(EXEC): $(OBJS)
	$(CC) $(OBJS) -o $(EXEC) $(LDFLAGS)

# ** Compilation des fichiers objets dans bin/ **
$(BIN_DIR)/%.o: $(SRC_DIR)/%.c $(HEADERS) | $(BIN_DIR)
	$(CC) $(CFLAGS) -c $< -g -o $@

# ** Création du répertoire bin/ s'il n'existe pas **
$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# ** Nettoyage des fichiers objets **
clean:
	rm -rf $(BIN_DIR)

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