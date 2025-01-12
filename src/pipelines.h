#ifndef PIPELINES_H
#define PIPELINES_H

#include "commande_struct.h"

#define MAX_PIPE 10

// Fonction principale pour exécuter une commande avec des pipes
int execute_pipelines(char **cmd);

// Fonction interne pour exécuter les commandes
int execute_pipelines_internal(commande *cmds, int cmd_count);

// Fonction pour parser les commandes
commande* parse_pipeline_commands(char **cmd, int *cmd_count);

#endif /* PIPELINES_H */
