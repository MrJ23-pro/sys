Systèmes L3 2024-2025
=================

**Conseil :** cloner ce dépôt et travailler directement dans le répertoire cloné.

```bash
git clone git@moule.informatique.univ-paris-diderot.fr:enseignant/sy5-2024-2025.git
...
git pull
```
(ce mode de clonage nécessite une authentification par le protocole `ssh`
et non `http`, cf TP nº1)

Autre option, plus compliquée mais ouvrant plus de perspectives :
commencer par faire un `fork` de ce dépôt depuis l'interface `gitlab`, ce
qui va créer un dépôt dont vous serez propriétaire, puis cloner ce
nouveau dépôt. Vous pourrez alors modifier votre dépôt comme bon vous
semble (notamment y ajouter votre travail personnel), tout en gardant la
possibilité d'y intégrer les évolutions futures du dépôt du cours par un
simple clic sur le bouton `update fork` qui apparaîtra le cas échéant.


# Équipe pédagogique

| | | |
|---:|---|---|
| amphi + TP groupe MI | Enseignant | anonyme@example.invalid |
| TP groupes INFO 1/BIO et 2/JAP | Enseignant |  anonyme@example.invalid |
| TP groupe INFO 3 | Enseignant | anonyme@example.invalid |
| TP groupe INFO 4 | Enseignant | anonyme@example.invalid |
| TP groupe INFO 5 | Enseignant | anonyme@example.invalid |


# Suggestions pour réviser le C

* _Modern C_, de Jens Gustedt, 2020 (Manning Publications), [disponible en
  ligne](https://gustedt.gitlabpages.inria.fr/modern-c/)
* [un tutoriel qui a une bonne
  tête](https://zestedesavoir.com/tutoriels/755/le-langage-c-1/); voir la
  section II en particulier.

# Suggestions de ressources externes 

Attention, ces ressources traitent beaucoup plus que le contenu du cours,
il est facile de s'y perdre...

* _UNIX, Programmation et communication_, J.-M. Rifflet et J.-B. Yunès, Dunod
* _Modern Operating Systems_, A. Tanenbaum, Pearson; les 2e et 3e éditions ont été traduites en français (_Systèmes d'exploitation_)
* [The Linux Programming Interface](https://man7.org/tlpi/), Michael Kerrisk
* [le manuel de POSIX](https://pubs.opengroup.org/onlinepubs/9699919799/)


# Modalités d'évaluation

La note finale tiendra compte des éléments suivants :
* assiduité (vérification systématique de la présence en TD/TP)
* 2 QCMs (sans doute fin octobre et courant décembre)
* projet (énoncé donné fin octobre, échéancier à respecter, rendu et
  soutenance)
* examen écrit


### QCM nº1 

Le premier QCM aura lieu durant le CM nº7 (23 octobre 2024). Il portera
sur l'intégralité des cours 1 à 5.

Répartition dans les deux amphis à venir.


# Cours

* [cours nº1](Cours/cours_1.pdf) : introduction, rôle d'un système
  d'exploitation, notions de processus, de fichier, d'appel système

* cours nº2 : `open` et `close`;
  tables des inoeuds (virtuels), des fichiers ouverts, des descripteurs;
  rôle des compteurs;
  flags et opérateurs logiques binaires;
  pointeur de position courante;
  `read`, `write` (à suivre au prochain cours);
  [slides](Cours/cours_2.pdf) + [programmes](Cours/code-cours-2) présentés en cours

* cours nº3 : retour sur `read` et `write`; `lseek`; les entrés/sorties
  via la bibliothèque standard;
  [slides](Cours/cours_3.pdf) +
  [programmes](Cours/code-cours-3) présentés en cours

* cours nº4 : duplication de descripteurs et redirections; 
  différentes stratégies pour stocker les fichiers; inoeuds (physiques); 
  consultation avec `stat` et dérivés;
  [slides](Cours/cours_4.pdf) +
  [programmes](Cours/code-cours-4) présentés en cours

* cours nº5 : organisation du SGF; ouverture et parcours de répertoires;
  [slides](Cours/cours_5.pdf) +
  [programmes](Cours/code-cours-5) présentés en cours

* cours nº6 : organisation du SGF, suite et fin; début du cours sur les
  processus; [slides](Cours/cours_6.pdf) +
  [programmes](Cours/code-cours-6) présentés en cours

* cours nº7 : processus, suite; [slides](Cours/cours_7.pdf) +
  [programmes](Cours/code-cours-7) présentés en cours (+ un exemple
  encore plus simple de `fork`)

* cours nº8 : processus, suite; [slides](Cours/cours_8.pdf) +
  [programmes](Cours/code-cours-8) présentés en cours 

* cours nº9 : communication par tubes; [slides](Cours/cours_9.pdf) +
  [programmes](Cours/code-cours-9) présentés en cours + un programme
  additionnel montrant que `yes` est mal écrit et provoque des écritures
  non atomiques

* cours nº10 : tubes, suite; [slides](Cours/cours_10.pdf) +
  [programmes](Cours/code-cours-10) présentés en cours 


# TD et TP

* [énoncé de TP nº1](TP/TP1/tp1.pdf) : `ssh` et rappels
* [énoncé de TP nº2](TP/TP2/tp2.md) : entrées-sorties
* [énoncé de TP nº3](TP/TP3/tp3.md) : entrées-sorties, encore
* [énoncé de TP nº4](TP/TP4/tp4.md) : manipulation d'archives `tar`
* [énoncé de TP nº5](TP/TP5/tp5.md) : manipulation d'archives `tar`, suite
* [énoncé de TP nº6](TP/TP6/tp6.md) : parcours d'arborescences
* [énoncé de TD nº7](TP/TD7/td7.pdf) : création de processus
* [énoncé de TP nº8](TP/TP8/tp8.md) : synchronisation père-fils avec `wait`
* [énoncé de TP nº9](TP/TP9/tp9.md) : communication et synchronisation par tubes


# Projet

Le [sujet du projet](Projet/projet.md) est disponible.

Un [script de test](Projet/test.sh) est fourni. Pour l'utiliser, vous
devez le placer à la racine de votre projet _sur une machine linux_, de 
préférence une machine de l'UFR.

[Liste des équipes](Projet/equipes.md) déclarées.

Par ailleurs, nous avons ouvert un [serveur
discord](https://discord.gg/DsAWzppbCG) avec en particulier un salon
dédié aux questions concernant le projet, et un autre pour faciliter les
prises de contact si vous avez du mal à constituer une équipe.

# Sujets d'examen

* [échantillon de questions de QCM](echantillon-qcm.pdf)

