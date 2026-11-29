/*
 * ============================================================================
 *  TP Chapitre 4 - Gestion de l'interface utilisateur pour systèmes de fichiers
 *  Partie 1 : Interface en ligne de commande (CLI)
 *
 *  Cours        : Conception des systèmes d'exploitation - Génie Logiciel, niveau 5
 *  Nom et Prénom: DONFACK WAMBA DYLANN OLIVIER
 *
 *  Compilation  : gcc -Wall -Wextra -o mini_shell mini_shell.c
 *  Exécution    : ./mini_shell            (mode interactif)
 *                 ./mini_shell < tests/scenario.txt   (mode script)
 *
 *  Exercices traités :
 *    - Exercice 1 : main() complété (prompt, lecture, parsing, appel de la commande, exit)
 *    - Exercice 2 : commande pwd (remontée via les pointeurs parent + pile)
 *    - Exercice 3 : commande touch (création d'un fichier vide FILE_TYPE)
 *    - Objectif du TP : commande rm (suppression d'un fichier ou d'un répertoire)
 * ============================================================================
 */
#define _POSIX_C_SOURCE 200809L   /* pour isatty() / fileno() sous Linux */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#define isatty _isatty
#define fileno _fileno
#else
#include <unistd.h>
#endif

#define MAX_NAME     50
#define MAX_CHILDREN 20
#define MAX_COMMAND  256
#define MAX_ARGS     8     /* commande + 7 arguments maximum            */
#define MAX_DEPTH    128   /* profondeur maximale gérée par pwd (pile)  */

/* ------------------------------------------------------------------------ */
/*  Structure de données (fournie)                                          */
/* ------------------------------------------------------------------------ */
typedef enum { FILE_TYPE, DIR_TYPE } NodeType;

typedef struct Node {
    char name[MAX_NAME];
    NodeType type;
    struct Node *parent;
    struct Node *children[MAX_CHILDREN];
    int num_children;
} Node;

/* ------------------------------------------------------------------------ */
/*  Fonctions fournies par l'énoncé                                         */
/* ------------------------------------------------------------------------ */

// Fonction pour créer un nouveau nœud
Node* create_node(const char *name, NodeType type, Node *parent) {
    Node *node = (Node*)malloc(sizeof(Node));
    if (node == NULL) {                       /* ajout : contrôle de l'allocation */
        fprintf(stderr, "Erreur: mémoire insuffisante\n");
        exit(EXIT_FAILURE);
    }
    strcpy(node->name, name);                 /* sûr : la longueur est vérifiée avant l'appel */
    node->type = type;
    node->parent = parent;
    node->num_children = 0;
    return node;
}

// Fonction pour afficher le contenu d'un répertoire (ls)
void command_ls(Node *current_dir) {
    printf("Contenu de %s:\n", current_dir->name);
    if (current_dir->num_children == 0) printf("(vide)\n");   /* ajout */
    for (int i = 0; i < current_dir->num_children; i++) {
        Node *child = current_dir->children[i];
        char type = (child->type == DIR_TYPE) ? 'd' : '-';
        printf("%c  %s\n", type, child->name);
    }
}

/* ------------------------------------------------------------------------ */
/*  Fonctions utilitaires (ajoutées)                                        */
/* ------------------------------------------------------------------------ */

/* Cherche un enfant direct par son nom ; renvoie NULL s'il n'existe pas. */
Node* find_child(Node *dir, const char *name) {
    for (int i = 0; i < dir->num_children; i++) {
        if (strcmp(dir->children[i]->name, name) == 0) {
            return dir->children[i];
        }
    }
    return NULL;
}

/* Vérifie qu'un nom est utilisable : non vide, pas trop long, sans '/',
 * et différent de "." et "..". Affiche la cause en cas de refus. */
int is_valid_name(const char *name) {
    if (name == NULL || name[0] == '\0') {
        printf("Erreur: nom vide\n");
        return 0;
    }
    if (strlen(name) >= MAX_NAME) {
        printf("Erreur: nom trop long (%d caractères maximum)\n", MAX_NAME - 1);
        return 0;
    }
    if (strchr(name, '/') != NULL || strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        printf("Erreur: nom '%s' invalide\n", name);
        return 0;
    }
    return 1;
}

/* Libère récursivement un nœud et toute sa descendance. */
void free_tree(Node *node) {
    if (node == NULL) return;
    for (int i = 0; i < node->num_children; i++) {
        free_tree(node->children[i]);
    }
    free(node);
}

/* ------------------------------------------------------------------------ */
/*  Fonctions fournies (complétées par des contrôles)                       */
/* ------------------------------------------------------------------------ */

// Fonction pour créer un répertoire (mkdir)
void command_mkdir(Node *current_dir, const char *dirname) {
    if (!is_valid_name(dirname)) return;                       /* ajout */
    if (find_child(current_dir, dirname) != NULL) {            /* ajout : unicité du nom */
        printf("Erreur: '%s' existe déjà dans ce répertoire\n", dirname);
        return;
    }
    if (current_dir->num_children >= MAX_CHILDREN) {
        printf("Erreur: Trop d'éléments dans ce répertoire\n");
        return;
    }
    Node *new_dir = create_node(dirname, DIR_TYPE, current_dir);
    current_dir->children[current_dir->num_children++] = new_dir;
    printf("✓ Répertoire '%s' créé\n", dirname);
}

// Fonction pour changer de répertoire (cd)
Node* command_cd(Node *current_dir, const char *path) {
    if (strcmp(path, "..") == 0) {
        if (current_dir->parent != NULL) {
            return current_dir->parent;
        } else {
            printf("Déjà à la racine\n");
            return current_dir;
        }
    }

    for (int i = 0; i < current_dir->num_children; i++) {
        if (strcmp(current_dir->children[i]->name, path) == 0) {
            if (current_dir->children[i]->type == DIR_TYPE) {
                return current_dir->children[i];
            } else {
                printf("'%s' n'est pas un répertoire\n", path);
                return current_dir;
            }
        }
    }
    printf("Répertoire '%s' introuvable\n", path);
    return current_dir;
}

/* ------------------------------------------------------------------------ */
/*  Exercice 2 : commande pwd                                               */
/*  On remonte de nœud en nœud via les pointeurs parent en empilant les     */
/*  noms, puis on dépile pour afficher de la racine vers le courant.        */
/* ------------------------------------------------------------------------ */
void command_pwd(Node *current_dir) {
    const char *stack[MAX_DEPTH];   /* pile des noms rencontrés */
    int top = 0;
    Node *node = current_dir;

    /* Empiler : du répertoire courant jusqu'à la racine (exclue, son nom est "/") */
    while (node != NULL && node->parent != NULL && top < MAX_DEPTH) {
        stack[top++] = node->name;
        node = node->parent;
    }

    if (top == 0) {                 /* on est à la racine */
        printf("/\n");
        return;
    }

    /* Dépiler : affichage dans l'ordre inverse (racine -> courant) */
    while (top > 0) {
        printf("/%s", stack[--top]);
    }
    printf("\n");
}

/* ------------------------------------------------------------------------ */
/*  Exercice 3 : commande touch                                             */
/*  Crée un fichier vide (FILE_TYPE) dans le répertoire courant.            */
/* ------------------------------------------------------------------------ */
void command_touch(Node *current_dir, const char *filename) {
    if (!is_valid_name(filename)) return;

    Node *existing = find_child(current_dir, filename);
    if (existing != NULL) {
        if (existing->type == FILE_TYPE) {
            printf("Le fichier '%s' existe déjà\n", filename);
        } else {
            printf("Erreur: '%s' est un répertoire\n", filename);
        }
        return;
    }
    if (current_dir->num_children >= MAX_CHILDREN) {
        printf("Erreur: Trop d'éléments dans ce répertoire\n");
        return;
    }
    Node *new_file = create_node(filename, FILE_TYPE, current_dir);
    current_dir->children[current_dir->num_children++] = new_file;
    printf("✓ Fichier '%s' créé\n", filename);
}

/* ------------------------------------------------------------------------ */
/*  Objectif du TP : commande rm                                            */
/*  rm <nom>     : supprime un fichier ou un répertoire vide                */
/*  rm -r <nom>  : supprime un répertoire et tout son contenu               */
/* ------------------------------------------------------------------------ */
void command_rm(Node *current_dir, const char *name, int recursive) {
    int index = -1;
    for (int i = 0; i < current_dir->num_children; i++) {
        if (strcmp(current_dir->children[i]->name, name) == 0) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        printf("Erreur: '%s' introuvable\n", name);
        return;
    }

    Node *target = current_dir->children[index];
    if (target->type == DIR_TYPE && target->num_children > 0 && !recursive) {
        printf("Erreur: le répertoire '%s' n'est pas vide (utilisez rm -r)\n", name);
        return;
    }

    /* 1) retirer la référence dans le parent (décalage du tableau) */
    for (int j = index; j < current_dir->num_children - 1; j++) {
        current_dir->children[j] = current_dir->children[j + 1];
    }
    current_dir->num_children--;

    /* 2) libérer la mémoire du nœud et de sa descendance */
    printf("✓ '%s' supprimé\n", name);
    free_tree(target);
}

void command_help(void) {
    printf("Commandes disponibles :\n");
    printf("  ls                 lister le répertoire courant\n");
    printf("  cd <nom> | .. | /  changer de répertoire\n");
    printf("  pwd                afficher le chemin complet\n");
    printf("  mkdir <nom>...     créer un ou plusieurs répertoires\n");
    printf("  touch <nom>...     créer un ou plusieurs fichiers vides\n");
    printf("  rm [-r] <nom>...   supprimer (-r : répertoire non vide)\n");
    printf("  help               afficher cette aide\n");
    printf("  exit               quitter\n");
}

/* ------------------------------------------------------------------------ */
/*  Parser : découpe la ligne en mots avec strtok().                        */
/*  argv[0] = la commande, argv[1..] = ses arguments. Renvoie argc.         */
/* ------------------------------------------------------------------------ */
int parse_command(char *line, char *argv[], int max_args) {
    int argc = 0;
    char *token = strtok(line, " \t");
    while (token != NULL && argc < max_args) {
        argv[argc++] = token;
        token = strtok(NULL, " \t");
    }
    return argc;
}

/* ------------------------------------------------------------------------ */
/*  Exercice 1 : main() complété                                            */
/* ------------------------------------------------------------------------ */
int main(void) {
    // Créer le nœud racine
    Node *root = create_node("/", DIR_TYPE, NULL);
    Node *current = root;
    char command[MAX_COMMAND];
    char *argv[MAX_ARGS];
    int interactive = isatty(fileno(stdin));   /* faux si l'entrée est un fichier */

    printf("Mini-shell - système de fichiers en mémoire. Tapez 'help' pour l'aide.\n");

    // Boucle principale
    while (1) {
        // 1. Afficher le prompt avec le nom du répertoire courant
        printf("%s$ ", current->name);
        fflush(stdout);

        // 2. Lire la commande (NULL = fin de fichier ou Ctrl+D)
        if (fgets(command, MAX_COMMAND, stdin) == NULL) {
            printf("\n");
            break;
        }

        /* Ligne trop longue : on vide le reste pour ne pas l'interpréter */
        if (strchr(command, '\n') == NULL && !feof(stdin)) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }
            printf("Erreur: commande trop longue (%d caractères maximum)\n", MAX_COMMAND - 2);
            continue;
        }
        command[strcspn(command, "\r\n")] = '\0';   /* retirer le saut de ligne */

        if (!interactive) {          /* en mode script, on affiche la commande lue */
            printf("%s\n", command);
        }

        // 3. Parser : séparer la commande et ses arguments
        int argc = parse_command(command, argv, MAX_ARGS);
        if (argc == 0) continue;     /* ligne vide */
        char *cmd = argv[0];

        // 4. Appeler la fonction appropriée
        if (strcmp(cmd, "exit") == 0) {               // 5. Quitter
            break;
        } else if (strcmp(cmd, "ls") == 0) {
            command_ls(current);
        } else if (strcmp(cmd, "cd") == 0) {
            if (argc < 2 || strcmp(argv[1], "/") == 0) {
                current = root;                        /* cd seul ou cd / : racine */
            } else {
                current = command_cd(current, argv[1]);
            }
        } else if (strcmp(cmd, "pwd") == 0) {
            command_pwd(current);
        } else if (strcmp(cmd, "mkdir") == 0) {
            if (argc < 2) printf("Usage: mkdir <nom>...\n");
            for (int i = 1; i < argc; i++) command_mkdir(current, argv[i]);
        } else if (strcmp(cmd, "touch") == 0) {
            if (argc < 2) printf("Usage: touch <nom>...\n");
            for (int i = 1; i < argc; i++) command_touch(current, argv[i]);
        } else if (strcmp(cmd, "rm") == 0) {
            int recursive = (argc > 1 && strcmp(argv[1], "-r") == 0);
            int first = recursive ? 2 : 1;
            if (argc <= first) printf("Usage: rm [-r] <nom>...\n");
            for (int i = first; i < argc; i++) command_rm(current, argv[i], recursive);
        } else if (strcmp(cmd, "help") == 0) {
            command_help();
        } else {
            printf("Commande inconnue: '%s' (tapez 'help')\n", cmd);
        }
    }

    free_tree(root);                 /* libération de toute l'arborescence */
    printf("Au revoir !\n");
    return 0;
}
