# TP Chapitre 4 — Gestion de l'interface utilisateur pour systèmes de fichiers

| | |
|---|---|
| **Cours** | Conception des systèmes d'exploitation |
| **Nom et Prénom** | DONFACK WAMBA DYLANN OLIVIER |

Ce dépôt contient les trois parties du TP : un shell en ligne de commande en C qui gère une arborescence en mémoire (partie 1), son extension avec la navigation dans l'arbre (partie 2) et un gestionnaire de fichiers graphique en Python/Tkinter (partie 3). Les 9 exercices sont réalisés et testés.

## Contenu du dépôt

| Dossier | Fichier principal | Exercices |
|---|---|---|
| `partie1_cli/` | `mini_shell.c` | Ex1 `main()` + parser · Ex2 `pwd` · Ex3 `touch` · `rm` (objectif du TP) |
| `partie2_navigation/` | `mini_shell_nav.c` | Ex1 `find_node()` · Ex2 `tree` · Ex3 `cp` · chemins absolus/relatifs |
| `partie3_gui/` | `gestionnaire_fichiers.py` | Ex1 double-clic · Ex2 bouton « ↑ Remonter » · Ex3 icônes |

Chaque dossier contient ses tests : `tests/scenario.txt` + `tests/resultat.txt` (parties 1 et 2), `test_gestionnaire.py` (partie 3).

## Prérequis

- `gcc` et `make` (Linux, WSL, MinGW ou MSYS2 sous Windows)
- Python 3 avec Tkinter (`sudo apt install python3-tk` sous Ubuntu ; inclus dans l'installateur Windows de python.org)

## Compilation et exécution

```bash
make                 # compile les parties 1 et 2
make test            # rejoue les scénarios C + lance les 11 tests de la GUI

./partie1_cli/mini_shell
./partie2_navigation/mini_shell_nav
python3 partie3_gui/gestionnaire_fichiers.py
```

Sans `make` : `gcc -Wall -Wextra -o mini_shell mini_shell.c` dans le dossier de la partie concernée.
Sous la console Windows, taper `chcp 65001` avant de lancer les shells pour afficher correctement ✓, ├, └.

## Partie 1 — Interface en ligne de commande

Le programme affiche un prompt `nom_du_répertoire$ `, lit la ligne avec `fgets`, la découpe avec `strtok` (commande + arguments), puis appelle la fonction correspondante.

| Commande | Rôle |
|---|---|
| `ls` | liste le répertoire courant (`d` = répertoire, `-` = fichier) |
| `cd <nom>` · `cd ..` · `cd /` | change de répertoire |
| `pwd` | affiche le chemin complet (**Ex2** : remontée des pointeurs `parent` + pile) |
| `mkdir <nom>...` | crée un ou plusieurs répertoires |
| `touch <nom>...` | crée un ou plusieurs fichiers vides `FILE_TYPE` (**Ex3**) |
| `rm [-r] <nom>...` | supprime un fichier ou un répertoire vide ; `-r` pour un répertoire non vide |
| `help` · `exit` | aide · quitter (Ctrl+D aussi) |

Choix : les fonctions fournies sont conservées ; on leur ajoute des contrôles (nom vide, nom trop long, nom déjà utilisé dans le répertoire, répertoire plein). `rm` retire la référence dans le parent puis libère la mémoire ; à la sortie, toute l'arborescence est libérée.

## Partie 2 — Navigation et manipulation de l'arborescence

Toutes les commandes de la partie 1, plus :

| Commande | Rôle |
|---|---|
| `find <nom>` | **Ex1** — recherche récursive `find_node()` dans toute l'arborescence, affiche le chemin absolu |
| `tree [chemin]` | **Ex2** — affiche l'arbre avec `├──`, `└──`, `│` et un résumé |
| `cp <source> <destination>` | **Ex3** — copie un fichier vers un répertoire (même nom) ou sous un nouveau nom |
| `dfs` | parcours en profondeur `traverse_dfs()` fourni |
| `demo` | crée l'arborescence d'exemple de l'énoncé |

Les chemins absolus (`/home/user`) et relatifs (`../photos`, `home/user/documents`) sont acceptés par `cd`, `ls`, `mkdir`, `touch`, `rm`, `tree` et `cp`. `pwd` utilise désormais `get_absolute_path()` fourni. `rm` refuse de supprimer le répertoire courant ou l'un de ses parents.

Exemple (`demo` puis `tree`) :

```
/
├── home
│   └── user
│       ├── documents
│       │   ├── rapport.txt
│       │   └── cours_se.pdf
│       ├── photos
│       │   └── vacances.jpg
│       └── notes.txt
└── etc
    └── config.txt

5 répertoire(s), 5 fichier(s)
```

## Partie 3 — Interface graphique simple

- **Ex1** — double-clic : sur un dossier, on entre dedans ; sur un fichier, son contenu s'affiche dans une boîte de dialogue.
- **Ex2** — bouton « ↑ Remonter » à gauche de la barre d'adresse (grisé à la racine ; touche Retour arrière en raccourci).
- **Ex3** — icônes 16×16 dessinées en code (`PhotoImage.put`) : dossier jaune, page blanche ; aucun fichier image externe.
- Méthodes du squelette complétées : barre d'adresse (chemins absolus et relatifs), Créer dossier, Créer fichier, Supprimer (avec confirmation), barre d'état.

| Liste d'un dossier | Contenu d'un fichier (double-clic) |
|---|---|
| ![Liste](partie3_gui/capture_liste.png) | ![Contenu](partie3_gui/capture_contenu_fichier.png) |

## Rapport de tests

| Partie | Méthode | Cas testés | Résultat |
|---|---|---|---|
| 1 | Scénario rejoué (`partie1_cli/tests/scenario.txt`, 37 commandes) | création, doublons, `touch` sur un répertoire, `cd` sur un fichier ou un nom inconnu, `cd ..` à la racine, `pwd` à plusieurs niveaux, `rm` / `rm -r`, nom trop long, commande inconnue | Conforme — sortie dans `tests/resultat.txt` |
| 2 | Scénario rejoué (`partie2_navigation/tests/scenario.txt`, 29 commandes) | `tree`, `dfs`, `find` (fichier, dossier, absent), chemins absolus/relatifs, `cp` (vers dossier, nouveau nom, recherche par nom, doublon, répertoire, source absente, destination absente), `rm` protégé | Conforme — sortie dans `tests/resultat.txt` |
| 3 | 11 tests `unittest` (`test_gestionnaire.py`) + test manuel | double-clic simulé (dossier, fichier), Remonter (et à la racine), icônes, barre d'adresse (valide, relative, inexistante), créer dossier/fichier, doublon, supprimer | 11/11 OK |
| 1 et 2 | Valgrind (`--leak-check=full`) | fuites et accès mémoire | 0 erreur, 0 fuite |

## Limites et améliorations possibles

- Les nœuds C ne portent que le nom et le type : `cp` copie ces métadonnées ; un champ contenu/taille/date permettrait d'ajouter `cat` et `echo`.
- `MAX_CHILDREN` limite un répertoire à 20 éléments ; un tableau dynamique (`realloc`) lèverait cette limite.
- L'arborescence n'est pas sauvegardée sur disque à la fermeture.
