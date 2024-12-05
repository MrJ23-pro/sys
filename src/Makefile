# Répertoires source et build
SRC_DIR = .
BUILD_DIR = build
TARGET = fsh

# Fichiers source
SRC = $(SRC_DIR)/main.c \
      $(SRC_DIR)/external_command.c \
      $(SRC_DIR)/internal_command.c \
      $(SRC_DIR)/iterative_command.c \
      $(SRC_DIR)/shell.c

# Fichiers objets
OBJ = $(SRC:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

# Options de compilation
CC = gcc
CFLAGS = -Wall -Wextra -Werror -I$(SRC_DIR)
LDFLAGS = -lreadline -lncurses

# Règle par défaut
all: $(TARGET)

# Création de l'exécutable
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(LDFLAGS)

# Compilation des fichiers .c en .o
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Nettoyage
clean:
	rm -rf $(BUILD_DIR) $(TARGET)

.PHONY: all clean