# Documentation Technique du Shell FSH
## Projet Systèmes d'Exploitation

## Introduction

Cette documentation présente l'implémentation d'un shell interactif en langage C, développé dans le cadre du cours de Systèmes d'Exploitation. Le projet met en application les concepts fondamentaux des systèmes UNIX, notamment :

- La gestion des processus
- Les mécanismes de communication inter-processus
- La manipulation des descripteurs de fichiers
- La gestion des signaux système

## Spécifications Techniques

Le shell implémente les fonctionnalités suivantes :
1. Exécution de commandes système
2. Redirections des flux d'entrée/sortie
3. Pipelines de commandes
4. Structures de contrôle (if, for)
5. Gestion des interruptions (SIGINT)

## Architecture Logicielle

L'architecture adopte une approche modulaire structurée en plusieurs composants :

### Module Principal (main.c)
- Implémentation de la boucle REPL (Read-Eval-Print Loop)
- Configuration des handlers de signaux
- Initialisation de l'interface utilisateur via readline

### Module d'Analyse (shell.c)
- Analyse syntaxique des commandes
- Distribution vers les modules d'exécution appropriés

### Modules d'Exécution

#### 1. Commandes Système (external_command.c)
Responsabilités :
- Création de processus fils (fork)
- Exécution de programmes externes (exec)
- Supervision des processus enfants

#### 2. Commandes Internes (internal_command.c)
Implémentation des commandes intégrées :
- Gestion du répertoire courant (cd)
- Terminaison du shell (exit)
- Manipulation de l'environnement

### Modules de Contrôle de Flux

#### 1. Structures Itératives (iterative_command.c)
Implémentation de la boucle for :
- Parcours de répertoires
- Gestion des variables d'itération
- Exécution des blocs d'instructions

#### 2. Structures Conditionnelles (ifcommande.c)
Gestion des conditions :
- Évaluation des expressions
- Exécution conditionnelle

### Modules de Communication

#### 1. Redirections (redirections.c)
Gestion des flux :
- Redirection entrée standard (<)
- Redirection sortie standard (>)
- Redirection erreur standard (2>)
- Redirection erreur sortie (2>>)
- Redirection sortie standard (>>)
- Redirection sortie standard (>|)
- Redirection erreur sortie (2>|)





#### 2. Pipelines (pipelines.c)
Communication inter-processus :
- Création et configuration des pipes
- Chaînage des commandes
- Synchronisation des processus

## Structures de Données

### 1. Structure de Commande
```c
typedef struct {
    char **arguments;  // Tableau d'arguments
    size_t taille;     // Nombre d'arguments
} CommandeStructure;
```

### 2. Descripteurs de Pipeline
- Matrices de descripteurs pour les pipes
- Tableau des PID des processus

## Algorithmes Principaux

### 1. Exécution Pipeline
```
Procédure ExecutePipeline(commandes[]):
    1. Déterminer nombre_commandes
    2. Allouer pipes[nombre_commandes-1]
    3. Pour chaque commande dans commandes:
        a. Créer pipe si nécessaire
        b. Fork processus
        c. Dans le fils:
           - Configurer redirections
           - Exécuter commande
        d. Dans le parent:
           - Fermer descripteurs inutilisés
    4. Attendre terminaison des fils
```

### 2. Boucle Itérative
```
Procédure ExecuteFor(variable, source, commandes):
    1. Ouvrir répertoire source
    2. Pour chaque entrée dans source:
        a. Définir variable = entrée
        b. Exécuter commandes
    3. Fermer répertoire
```

## Gestion des Signaux

Implémentation d'un système robuste de gestion des signaux :
1. Configuration des handlers au démarrage
2. Capture de SIGINT (Ctrl+C)
3. Propagation aux processus fils
4. Restauration du contexte shell

## Aspects Techniques Notables

1. **Modularité**
   - Séparation des responsabilités
   - Interfaces bien définies
   - Couplage faible entre modules

2. **Fiabilité**
   - Gestion systématique des erreurs
   - Libération des ressources
   - Validation des entrées

3. **Extensibilité**
   - Architecture permettant l'ajout de fonctionnalités
   - Interfaces standardisées
   - Documentation du code

4. **Optimisation**
   - Utilisation optimisée des pipes
   - Minimisation des copies mémoire

## Conclusion

Cette implémentation démontre la maîtrise des concepts système fondamentaux :
- Gestion des processus
- Communication inter-processus
- Manipulation des descripteurs de fichiers
- Traitement des signaux système

L'architecture modulaire et les choix d'implémentation permettent d'obtenir un shell robuste et extensible, respectant les standards de programmation système.
