/*
 * ============================================================================
 *  TP Chapitre 4 - Gestion de l'interface utilisateur pour systèmes de fichiers
 *  Partie 2 : Navigation et manipulation de l'arborescence
 *
 *  Cours        : Conception des systèmes d'exploitation - Génie Logiciel, niveau 5
 *  Nom et Prénom: DONFACK WAMBA DYLANN OLIVIER
 *
 *  Compilation  : gcc -Wall -Wextra -o mini_shell_nav mini_shell_nav.c
 *  Exécution    : ./mini_shell_nav
 *                 ./mini_shell_nav < tests/scenario.txt   (mode script)
 *
 *  Reprend le shell de la partie 1 (ls, cd, pwd, mkdir, touch, rm) et ajoute :
 *    - parcours en profondeur traverse_dfs() (fourni)      -> commande dfs
 *    - chemin absolu get_absolute_path() (fourni)          -> utilisé par pwd
 *    - chemins absolus et relatifs (/a/b, ../x, ./y)       -> cd, ls, mkdir, touch, rm, cp, tree
 *    - Exercice 1 : find_node() recherche récursive        -> commande find
 *    - Exercice 2 : commande tree (symboles │ ├ └)
 *    - Exercice 3 : commande cp (copie d'un fichier)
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
#define MAX_ARGS     8
#define MAX_PATH     1024   /* taille maximale d'un chemin construit */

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

/* ======================================================================== */
/*  1. Base reprise de la partie 1                                          */
/* ======================================================================== */

Node* create_node(const char *name, NodeType type, Node *parent) {
    Node *node = (Node*)malloc(sizeof(Node));
    if (node == NULL) {
        fprintf(stderr, "Erreur: mémoire insuffisante\n");
        exit(EXIT_FAILURE);
    }
    strcpy(node->name, name);   /* la longueur est vérifiée avant l'appel */
    node->type = type;
    node->parent = parent;
    node->num_children = 0;
    return node;
}

Node* find_child(Node *dir, const char *name) {
    for (int i = 0; i < dir->num_children; i++) {
        if (strcmp(dir->children[i]->name, name) == 0) return dir->children[i];
    }
    return NULL;
}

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

void free_tree(Node *node) {
    if (node == NULL) return;
    for (int i = 0; i < node->num_children; i++) free_tree(node->children[i]);
    free(node);
}

/* Ajoute un enfant après les contrôles d'usage ; renvoie NULL en cas d'échec. */
Node* add_child(Node *dir, const char *name, NodeType type) {
    if (!is_valid_name(name)) return NULL;
    if (find_child(dir, name) != NULL) {
        printf("Erreur: '%s' existe déjà dans ce répertoire\n", name);
        return NULL;
    }
    if (dir->num_children >= MAX_CHILDREN) {
        printf("Erreur: Trop d'éléments dans ce répertoire\n");
        return NULL;
    }
    Node *node = create_node(name, type, dir);
    dir->children[dir->num_children++] = node;
    return node;
}

/* ======================================================================== */
/*  2. Fonctions fournies par l'énoncé de la partie 2                       */
/* ======================================================================== */

// Fonction de parcours en profondeur (DFS)
void traverse_dfs(Node *node, int level) {
    // Indentation selon le niveau
    for (int i = 0; i < level; i++) {
        printf("  ");
    }
    // Afficher le type et le nom
    char type = (node->type == DIR_TYPE) ? 'd' : '-';
    printf("%c %s\n", type, node->name);

    // Récursion sur les enfants
    if (node->type == DIR_TYPE) {
        for (int i = 0; i < node->num_children; i++) {
            traverse_dfs(node->children[i], level + 1);
        }
    }
}

// Fonction pour construire le chemin absolu
void get_absolute_path(Node *node, char *path) {
    if (node->parent == NULL) {   // C'est la racine
        strcpy(path, "/");
        return;
    }
    // Récursion pour construire le chemin
    get_absolute_path(node->parent, path);

    /* ajout : protection contre le dépassement du tampon */
    if (strlen(path) + strlen(node->name) + 2 > MAX_PATH) return;

    // Ajouter le nom du nœud actuel
    if (strcmp(path, "/") != 0) {
        strcat(path, "/");
    }
    strcat(path, node->name);
}

/* ======================================================================== */
/*  3. Gestion des chemins absolus et relatifs (objectif de la partie 2)    */
/* ======================================================================== */

/* Résout un chemin : absolu s'il commence par '/', sinon relatif au
 * répertoire courant. Gère "." et "..". Renvoie NULL si introuvable. */
Node* resolve_path(Node *root, Node *current, const char *path) {
    if (path == NULL || path[0] == '\0') return current;

    const char *p = path;
    Node *node = (path[0] == '/') ? root : current;
    char part[MAX_NAME];

    while (*p != '\0') {
        while (*p == '/') p++;                 /* sauter les '/' */
        if (*p == '\0') break;

        size_t len = strcspn(p, "/");          /* longueur du composant */
        if (len >= MAX_NAME) return NULL;
        memcpy(part, p, len);
        part[len] = '\0';
        p += len;

        if (strcmp(part, ".") == 0) continue;
        if (strcmp(part, "..") == 0) {
            if (node->parent != NULL) node = node->parent;
            continue;
        }
        if (node->type != DIR_TYPE) return NULL;
        node = find_child(node, part);
        if (node == NULL) return NULL;
    }
    return node;
}

/* Sépare "a/b/c" en répertoire parent résolu ("a/b") et dernier nom ("c").
 * name_out doit pouvoir contenir MAX_PATH caractères. */
Node* resolve_parent(Node *root, Node *current, const char *path, char *name_out) {
    char buffer[MAX_PATH];
    if (strlen(path) >= MAX_PATH) return NULL;
    strcpy(buffer, path);

    size_t len = strlen(buffer);
    while (len > 1 && buffer[len - 1] == '/') buffer[--len] = '\0';  /* "a/b/" -> "a/b" */

    Node *parent;
    char *slash = strrchr(buffer, '/');
    if (slash == NULL) {                       /* "nom"      -> parent = courant */
        parent = current;
        strcpy(name_out, buffer);
    } else if (slash == buffer) {              /* "/nom"     -> parent = racine  */
        parent = root;
        strcpy(name_out, slash + 1);
    } else {                                   /* "a/b/nom"  -> parent = a/b     */
        *slash = '\0';
        parent = resolve_path(root, current, buffer);
        strcpy(name_out, slash + 1);
    }
    if (parent == NULL || parent->type != DIR_TYPE) return NULL;
    return parent;
}

/* ======================================================================== */
/*  4. Commandes de base (partie 1) adaptées aux chemins                    */
/* ======================================================================== */

void command_ls(Node *root, Node *current, const char *path) {
    Node *dir = resolve_path(root, current, path);
    if (dir == NULL) {
        printf("ls: '%s' introuvable\n", path);
        return;
    }
    if (dir->type == FILE_TYPE) {              /* ls sur un fichier : on l'affiche */
        printf("-  %s\n", dir->name);
        return;
    }
    printf("Contenu de %s:\n", dir->name);
    if (dir->num_children == 0) printf("(vide)\n");
    for (int i = 0; i < dir->num_children; i++) {
        Node *child = dir->children[i];
        char type = (child->type == DIR_TYPE) ? 'd' : '-';
        printf("%c  %s\n", type, child->name);
    }
}

Node* command_cd(Node *root, Node *current, const char *path) {
    if (strcmp(path, "..") == 0 && current->parent == NULL) {
        printf("Déjà à la racine\n");
        return current;
    }
    Node *target = resolve_path(root, current, path);
    if (target == NULL) {
        printf("Répertoire '%s' introuvable\n", path);
        return current;
    }
    if (target->type != DIR_TYPE) {
        printf("'%s' n'est pas un répertoire\n", path);
        return current;
    }
    return target;
}

/* pwd s'appuie maintenant sur get_absolute_path() fourni par l'énoncé */
void command_pwd(Node *current) {
    char path[MAX_PATH];
    get_absolute_path(current, path);
    printf("%s\n", path);
}

void command_create(Node *root, Node *current, const char *path, NodeType type) {
    char name[MAX_PATH];
    Node *parent = resolve_parent(root, current, path, name);
    if (parent == NULL) {
        printf("Erreur: chemin '%s' introuvable\n", path);
        return;
    }
    if (add_child(parent, name, type) != NULL) {
        if (type == DIR_TYPE) printf("✓ Répertoire '%s' créé\n", name);
        else                  printf("✓ Fichier '%s' créé\n", name);
    }
}

/* Vrai si 'node' est 'target' ou se trouve à l'intérieur de 'target'. */
int is_inside(Node *node, Node *target) {
    for (Node *n = node; n != NULL; n = n->parent) {
        if (n == target) return 1;
    }
    return 0;
}

void command_rm(Node *root, Node *current, const char *path, int recursive) {
    char name[MAX_PATH];
    Node *parent = resolve_parent(root, current, path, name);
    Node *target = (parent != NULL) ? find_child(parent, name) : NULL;
    if (target == NULL) {
        printf("Erreur: '%s' introuvable\n", path);
        return;
    }
    if (is_inside(current, target)) {          /* protège le répertoire courant */
        printf("Erreur: impossible de supprimer '%s' (répertoire courant ou parent)\n", path);
        return;
    }
    if (target->type == DIR_TYPE && target->num_children > 0 && !recursive) {
        printf("Erreur: le répertoire '%s' n'est pas vide (utilisez rm -r)\n", path);
        return;
    }
    int index = 0;
    while (parent->children[index] != target) index++;
    for (int j = index; j < parent->num_children - 1; j++) {
        parent->children[j] = parent->children[j + 1];
    }
    parent->num_children--;
    printf("✓ '%s' supprimé\n", name);
    free_tree(target);
}

/* ======================================================================== */
/*  5. Exercice 1 : recherche récursive find_node()                         */
/* ======================================================================== */

Node* find_node(Node *root, const char *name) {
    if (root == NULL) return NULL;

    // Si le nom correspond, retourner le nœud
    if (strcmp(root->name, name) == 0) {
        return root;
    }
    // Sinon, chercher récursivement dans les enfants (parcours en profondeur)
    for (int i = 0; i < root->num_children; i++) {
        Node *found = find_node(root->children[i], name);
        if (found != NULL) {
            return found;
        }
    }
    // Retourner NULL si non trouvé
    return NULL;
}

void command_find(Node *root, const char *name) {
    Node *found = find_node(root, name);
    if (found == NULL) {
        printf("'%s' introuvable dans l'arborescence\n", name);
        return;
    }
    char path[MAX_PATH];
    get_absolute_path(found, path);
    printf("%s trouvé : %s\n", (found->type == DIR_TYPE) ? "Répertoire" : "Fichier", path);
}

/* ======================================================================== */
/*  6. Exercice 2 : commande tree                                           */
/*  prefix accumule "│   " (encore des frères à venir) ou "    " (dernier)  */
/* ======================================================================== */

void print_tree(Node *node, char *prefix, int *nb_dirs, int *nb_files) {
    for (int i = 0; i < node->num_children; i++) {
        Node *child = node->children[i];
        int is_last = (i == node->num_children - 1);

        printf("%s%s%s\n", prefix, is_last ? "└── " : "├── ", child->name);

        if (child->type == DIR_TYPE) {
            (*nb_dirs)++;
            size_t len = strlen(prefix);
            if (len + 8 < MAX_PATH) {
                strcat(prefix, is_last ? "    " : "│   ");
                print_tree(child, prefix, nb_dirs, nb_files);
                prefix[len] = '\0';            /* on retire ce qu'on a ajouté */
            }
        } else {
            (*nb_files)++;
        }
    }
}

void command_tree(Node *root, Node *current, const char *path) {
    Node *dir = resolve_path(root, current, path);
    if (dir == NULL || dir->type != DIR_TYPE) {
        printf("tree: '%s' n'est pas un répertoire valide\n", path ? path : "");
        return;
    }
    char title[MAX_PATH];
    char prefix[MAX_PATH] = "";
    int nb_dirs = 0, nb_files = 0;

    get_absolute_path(dir, title);
    printf("%s\n", title);
    print_tree(dir, prefix, &nb_dirs, &nb_files);
    printf("\n%d répertoire(s), %d fichier(s)\n", nb_dirs, nb_files);
}

/* ======================================================================== */
/*  7. Exercice 3 : commande cp                                             */
/*  cp <source> <destination>                                               */
/*    - destination = répertoire existant : copie sous le même nom          */
/*    - destination = nouveau nom         : copie sous ce nom               */
/* ======================================================================== */

void command_cp(Node *root, Node *current, const char *src_path, const char *dest_path) {
    char path[MAX_PATH];

    // 1. Rechercher le fichier source (par chemin, sinon dans toute l'arborescence)
    Node *src = resolve_path(root, current, src_path);
    if (src == NULL && strchr(src_path, '/') == NULL) {
        src = find_node(root, src_path);
        if (src != NULL) {
            get_absolute_path(src, path);
            printf("(source trouvée par recherche : %s)\n", path);
        }
    }

    // 2. Vérifier qu'il existe et que c'est bien un fichier
    if (src == NULL) {
        printf("cp: '%s' introuvable\n", src_path);
        return;
    }
    if (src->type != FILE_TYPE) {
        printf("cp: '%s' est un répertoire (seuls les fichiers sont copiés)\n", src_path);
        return;
    }

    // 3. Déterminer le répertoire de destination et le nom de la copie
    Node *dest_dir;
    char new_name[MAX_PATH];
    Node *dest = resolve_path(root, current, dest_path);
    if (dest != NULL && dest->type == DIR_TYPE) {
        dest_dir = dest;
        strcpy(new_name, src->name);
    } else if (dest != NULL) {
        printf("cp: '%s' existe déjà\n", dest_path);
        return;
    } else {
        dest_dir = resolve_parent(root, current, dest_path, new_name);
        if (dest_dir == NULL) {
            printf("cp: répertoire de destination de '%s' introuvable\n", dest_path);
            return;
        }
    }

    // 4. Créer un nouveau nœud avec les mêmes données (nom/type) et l'ajouter
    Node *copy = add_child(dest_dir, new_name, src->type);
    if (copy == NULL) return;          /* nom invalide, doublon ou répertoire plein */
    get_absolute_path(copy, path);
    printf("✓ '%s' copié vers %s\n", src->name, path);
}

/* ======================================================================== */
/*  8. Démonstration, aide, parser et boucle principale                     */
/* ======================================================================== */

/* Construit l'arborescence d'exemple de l'énoncé (sans messages). */
void command_demo(Node *root) {
    if (root->num_children > 0) {
        printf("demo: la racine n'est pas vide, rien n'a été créé\n");
        return;
    }
    Node *home = add_child(root, "home", DIR_TYPE);
    Node *user = add_child(home, "user", DIR_TYPE);
    Node *docs = add_child(user, "documents", DIR_TYPE);
    Node *photos = add_child(user, "photos", DIR_TYPE);
    add_child(docs, "rapport.txt", FILE_TYPE);
    add_child(docs, "cours_se.pdf", FILE_TYPE);
    add_child(photos, "vacances.jpg", FILE_TYPE);
    add_child(user, "notes.txt", FILE_TYPE);
    Node *etc = add_child(root, "etc", DIR_TYPE);
    add_child(etc, "config.txt", FILE_TYPE);
    printf("✓ Arborescence de démonstration créée (tapez 'tree')\n");
}

void command_help(void) {
    printf("Commandes disponibles (chemins absolus /a/b ou relatifs a/b, ../x) :\n");
    printf("  ls [chemin]           lister un répertoire\n");
    printf("  cd [chemin]           changer de répertoire (seul : racine)\n");
    printf("  pwd                   afficher le chemin absolu\n");
    printf("  mkdir <chemin>...     créer des répertoires\n");
    printf("  touch <chemin>...     créer des fichiers vides\n");
    printf("  rm [-r] <chemin>...   supprimer (-r : répertoire non vide)\n");
    printf("  find <nom>            rechercher dans toute l'arborescence\n");
    printf("  tree [chemin]         afficher l'arborescence\n");
    printf("  dfs                   parcours en profondeur depuis le répertoire courant\n");
    printf("  cp <source> <dest>    copier un fichier\n");
    printf("  demo                  créer une arborescence d'exemple\n");
    printf("  help | exit\n");
}

int parse_command(char *line, char *argv[], int max_args) {
    int argc = 0;
    char *token = strtok(line, " \t");
    while (token != NULL && argc < max_args) {
        argv[argc++] = token;
        token = strtok(NULL, " \t");
    }
    return argc;
}

int main(void) {
    Node *root = create_node("/", DIR_TYPE, NULL);
    Node *current = root;
    char command[MAX_COMMAND];
    char *argv[MAX_ARGS];
    int interactive = isatty(fileno(stdin));

    printf("Mini-shell v2 - navigation dans l'arborescence. Tapez 'help' pour l'aide.\n");

    while (1) {
        printf("%s$ ", current->name);
        fflush(stdout);

        if (fgets(command, MAX_COMMAND, stdin) == NULL) {
            printf("\n");
            break;
        }
        if (strchr(command, '\n') == NULL && !feof(stdin)) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }
            printf("Erreur: commande trop longue (%d caractères maximum)\n", MAX_COMMAND - 2);
            continue;
        }
        command[strcspn(command, "\r\n")] = '\0';
        if (!interactive) printf("%s\n", command);

        int argc = parse_command(command, argv, MAX_ARGS);
        if (argc == 0) continue;
        char *cmd = argv[0];

        if (strcmp(cmd, "exit") == 0) {
            break;
        } else if (strcmp(cmd, "ls") == 0) {
            command_ls(root, current, argc > 1 ? argv[1] : NULL);
        } else if (strcmp(cmd, "cd") == 0) {
            current = (argc < 2) ? root : command_cd(root, current, argv[1]);
        } else if (strcmp(cmd, "pwd") == 0) {
            command_pwd(current);
        } else if (strcmp(cmd, "mkdir") == 0 || strcmp(cmd, "touch") == 0) {
            NodeType type = (cmd[0] == 'm') ? DIR_TYPE : FILE_TYPE;
            if (argc < 2) printf("Usage: %s <chemin>...\n", cmd);
            for (int i = 1; i < argc; i++) command_create(root, current, argv[i], type);
        } else if (strcmp(cmd, "rm") == 0) {
            int recursive = (argc > 1 && strcmp(argv[1], "-r") == 0);
            int first = recursive ? 2 : 1;
            if (argc <= first) printf("Usage: rm [-r] <chemin>...\n");
            for (int i = first; i < argc; i++) command_rm(root, current, argv[i], recursive);
        } else if (strcmp(cmd, "find") == 0) {
            if (argc < 2) printf("Usage: find <nom>\n");
            else command_find(root, argv[1]);
        } else if (strcmp(cmd, "tree") == 0) {
            command_tree(root, current, argc > 1 ? argv[1] : NULL);
        } else if (strcmp(cmd, "dfs") == 0) {
            traverse_dfs(current, 0);
        } else if (strcmp(cmd, "cp") == 0) {
            if (argc < 3) printf("Usage: cp <source> <destination>\n");
            else command_cp(root, current, argv[1], argv[2]);
        } else if (strcmp(cmd, "demo") == 0) {
            command_demo(root);
        } else if (strcmp(cmd, "help") == 0) {
            command_help();
        } else {
            printf("Commande inconnue: '%s' (tapez 'help')\n", cmd);
        }
    }

    free_tree(root);
    printf("Au revoir !\n");
    return 0;
}
