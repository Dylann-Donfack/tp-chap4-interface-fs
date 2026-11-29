"""
===============================================================================
 TP Chapitre 4 - Gestion de l'interface utilisateur pour systèmes de fichiers
 Partie 3 : Interface graphique simple (Python / Tkinter)

 Cours         : Conception des systèmes d'exploitation - Génie Logiciel, niveau 5
 Nom et Prénom : DONFACK WAMBA DYLANN OLIVIER

 Exécution     : python3 gestionnaire_fichiers.py

 Exercices traités :
   - Exercice 1 : on_double_click() -> dossier : on y entre ; fichier : on affiche son contenu
   - Exercice 2 : bouton "↑ Remonter" -> retour au répertoire parent
   - Exercice 3 : icônes différentes pour les dossiers et les fichiers (images 16x16)
 Méthodes complétées en plus du squelette : navigate, get_current_path,
 create_folder, create_file, delete_item.
===============================================================================
"""
import tkinter as tk
from tkinter import ttk, simpledialog, messagebox


# ---------------------------------------------------------------------------
#  Modèle : l'arborescence en mémoire (équivalent Python de la struct Node)
# ---------------------------------------------------------------------------
def make_node(name, node_type, parent=None, content=""):
    """Crée un nœud {'name', 'type' ('dir' | 'file'), 'parent', 'children', 'content'}
    et l'attache à son parent, comme create_node() + children[] en C."""
    node = {"name": name, "type": node_type, "parent": parent,
            "children": [], "content": content}
    if parent is not None:
        parent["children"].append(node)
    return node


def build_sample_tree():
    """Arborescence de démonstration (même exemple que les parties 1 et 2)."""
    root = make_node("/", "dir")
    home = make_node("home", "dir", root)
    user = make_node("user", "dir", home)
    documents = make_node("documents", "dir", user)
    make_node("rapport.txt", "file", documents,
              "Rapport du TP 4\n\nInterface utilisateur pour un système de fichiers en mémoire.")
    make_node("cours_se.pdf", "file", documents, "[contenu binaire simulé]")
    photos = make_node("photos", "dir", user)
    make_node("vacances.jpg", "file", photos, "[image simulée]")
    make_node("notes.txt", "file", user, "- Finir le TP 4\n- Pousser sur GitHub Classroom")
    etc = make_node("etc", "dir", root)
    make_node("config.txt", "file", etc, "langue=fr\ntheme=clair")
    return root


# ---------------------------------------------------------------------------
#  Vue / contrôleur : le gestionnaire de fichiers
# ---------------------------------------------------------------------------
class FileManager:
    def __init__(self, root_node):
        self.root_node = root_node      # Racine de l'arborescence
        self.current_node = root_node
        self.item_nodes = {}            # identifiant de ligne Treeview -> nœud

        # Créer la fenêtre principale
        self.window = tk.Tk()
        self.window.title("Gestionnaire de fichiers")
        self.window.geometry("800x600")

        # Créer les icônes (Exercice 3) puis les widgets
        self.create_icons()
        self.create_widgets()

        # Charger le répertoire initial
        self.load_directory()

    # ----------------------------------------------------------------- icônes
    def create_icons(self):
        """Exercice 3 : deux images 16x16 dessinées en code (aucun fichier externe).
        On garde une référence (self.icons) sinon Python les efface de la mémoire."""
        folder = tk.PhotoImage(width=16, height=16)
        folder.put("#B8860B", to=(1, 2, 7, 5))      # onglet du dossier
        folder.put("#B8860B", to=(1, 4, 15, 14))    # contour
        folder.put("#F4C542", to=(2, 5, 14, 13))    # intérieur jaune

        document = tk.PhotoImage(width=16, height=16)
        document.put("#6B6B6B", to=(3, 1, 13, 15))  # contour de la page
        document.put("#FFFFFF", to=(4, 2, 12, 14))  # page blanche
        for y in (5, 8, 11):                         # lignes de texte
            document.put("#5B8DD6", to=(5, y, 11, y + 1))

        self.icons = {"dir": folder, "file": document}

    # ---------------------------------------------------------------- widgets
    def create_widgets(self):
        # Barre d'adresse (précédée du bouton Remonter - Exercice 2)
        address_frame = tk.Frame(self.window)
        address_frame.pack(fill=tk.X, padx=5, pady=5)

        self.up_button = tk.Button(address_frame, text="↑ Remonter", command=self.go_up)
        self.up_button.pack(side=tk.LEFT, padx=(0, 5))

        self.address_bar = tk.Entry(address_frame)
        self.address_bar.pack(side=tk.LEFT, fill=tk.X, expand=True)
        self.address_bar.bind('<Return>', self.navigate)

        # Liste de fichiers (Treeview) ; la colonne #0 porte l'icône
        style = ttk.Style(self.window)
        style.configure("Treeview", rowheight=22)
        self.file_list = ttk.Treeview(self.window, columns=('Type', 'Nom'),
                                      show='tree headings')
        self.file_list.heading('#0', text='')
        self.file_list.heading('Type', text='Type')
        self.file_list.heading('Nom', text='Nom')
        self.file_list.column('#0', width=40, stretch=False)
        self.file_list.column('Type', width=120, stretch=False)
        self.file_list.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)
        self.file_list.bind('<Double-1>', self.on_double_click)
        self.file_list.bind('<Return>', self.on_enter_key)
        self.window.bind('<BackSpace>', self.on_backspace)

        # Boutons d'action
        button_frame = tk.Frame(self.window)
        button_frame.pack(fill=tk.X, padx=5, pady=5)

        tk.Button(button_frame, text="Créer dossier",
                  command=self.create_folder).pack(side=tk.LEFT, padx=5)
        tk.Button(button_frame, text="Créer fichier",
                  command=self.create_file).pack(side=tk.LEFT, padx=5)
        tk.Button(button_frame, text="Supprimer",
                  command=self.delete_item).pack(side=tk.LEFT, padx=5)

        # Barre d'état
        self.status = tk.Label(self.window, anchor="w", relief=tk.SUNKEN, padx=5)
        self.status.pack(fill=tk.X, side=tk.BOTTOM)

    # ------------------------------------------------------- chargement / chemin
    def load_directory(self):
        # Fonction fournie : charge le répertoire actuel (+ icônes, Exercice 3)
        self.file_list.delete(*self.file_list.get_children())
        self.item_nodes.clear()

        for child in self.current_node['children']:
            item_type = 'Dossier' if child['type'] == 'dir' else 'Fichier'
            item_id = self.file_list.insert('', 'end', image=self.icons[child['type']],
                                            values=(item_type, child['name']),
                                            tags=(child['name'],))
            self.item_nodes[item_id] = child

        # Mettre à jour la barre d'adresse
        self.address_bar.delete(0, tk.END)
        self.address_bar.insert(0, self.get_current_path())

        # Ajouts : titre, bouton Remonter désactivé à la racine, barre d'état
        self.window.title(f"Gestionnaire de fichiers - {self.get_current_path()}")
        at_root = self.current_node['parent'] is None
        self.up_button.config(state=tk.DISABLED if at_root else tk.NORMAL)
        nb = len(self.current_node['children'])
        self.status.config(text=f"{nb} élément(s)")

    def get_current_path(self):
        """Chemin absolu : on remonte les parents (comme get_absolute_path en C)."""
        names = []
        node = self.current_node
        while node['parent'] is not None:
            names.append(node['name'])
            node = node['parent']
        return "/" + "/".join(reversed(names))

    def resolve_path(self, path):
        """Chemin absolu (/a/b) ou relatif (a/b, ../x) -> nœud, ou None."""
        node = self.root_node if path.startswith("/") else self.current_node
        for part in path.split("/"):
            if part in ("", "."):
                continue
            if part == "..":
                node = node['parent'] or node
                continue
            if node['type'] != 'dir':
                return None
            node = self.find_child(node, part)
            if node is None:
                return None
        return node

    @staticmethod
    def find_child(directory, name):
        for child in directory['children']:
            if child['name'] == name:
                return child
        return None

    # -------------------------------------------------------------- navigation
    def navigate(self, event=None):
        """Touche Entrée dans la barre d'adresse : aller au chemin saisi."""
        path = self.address_bar.get().strip()
        node = self.resolve_path(path)
        if node is None:
            messagebox.showerror("Chemin introuvable", f"'{path}' n'existe pas.",
                                 parent=self.window)
            self.load_directory()                  # remet le bon chemin dans la barre
        elif node['type'] == 'dir':
            self.current_node = node
            self.load_directory()
        else:
            self.current_node = node['parent']
            self.load_directory()
            self.show_file(node)

    def on_double_click(self, event):
        """Exercice 1 : gestion du double-clic."""
        # 1. Récupérer l'élément sélectionné (la ligne sous le curseur)
        item_id = self.file_list.identify_row(event.y)
        if not item_id:
            return                                  # double-clic dans le vide
        self.file_list.selection_set(item_id)
        self.open_item(item_id)

    def open_item(self, item_id):
        node = self.item_nodes.get(item_id)
        if node is None:
            return
        if node['type'] == 'dir':
            # 2. Dossier : changer le répertoire courant et recharger
            self.current_node = node
            self.load_directory()
        else:
            # 3. Fichier : afficher son contenu dans une boîte de dialogue
            self.show_file(node)

    def show_file(self, node):
        content = node['content'] if node['content'] else "(fichier vide)"
        messagebox.showinfo(f"Contenu de {node['name']}", content, parent=self.window)

    def go_up(self):
        """Exercice 2 : bouton '↑ Remonter' -> répertoire parent."""
        if self.current_node['parent'] is None:
            messagebox.showinfo("Information", "Déjà à la racine", parent=self.window)
            return
        self.current_node = self.current_node['parent']
        self.load_directory()

    def on_enter_key(self, event=None):
        selection = self.file_list.selection()
        if selection:
            self.open_item(selection[0])

    def on_backspace(self, event=None):
        if self.window.focus_get() is not self.address_bar:   # pas pendant la saisie
            if self.current_node['parent'] is not None:
                self.go_up()

    # -------------------------------------------------- création / suppression
    def validate_name(self, name):
        if name is None:
            return False                            # boîte annulée
        name = name.strip()
        if not name or "/" in name or name in (".", ".."):
            messagebox.showerror("Nom invalide", "Nom vide ou contenant '/'.",
                                 parent=self.window)
            return False
        if self.find_child(self.current_node, name) is not None:
            messagebox.showerror("Nom déjà utilisé",
                                 f"'{name}' existe déjà dans ce dossier.", parent=self.window)
            return False
        return True

    def create_folder(self):
        name = simpledialog.askstring("Créer dossier", "Nom du nouveau dossier :",
                                      parent=self.window)
        if self.validate_name(name):
            make_node(name.strip(), "dir", self.current_node)
            self.load_directory()

    def create_file(self):
        name = simpledialog.askstring("Créer fichier", "Nom du nouveau fichier :",
                                      parent=self.window)
        if self.validate_name(name):
            content = simpledialog.askstring("Contenu", "Contenu du fichier (optionnel) :",
                                             parent=self.window) or ""
            make_node(name.strip(), "file", self.current_node, content)
            self.load_directory()

    def delete_item(self):
        selection = self.file_list.selection()
        if not selection:
            messagebox.showwarning("Supprimer", "Sélectionnez d'abord un élément.",
                                   parent=self.window)
            return
        node = self.item_nodes[selection[0]]
        if node['type'] == 'dir' and node['children']:
            question = f"Supprimer le dossier '{node['name']}' et tout son contenu ?"
        else:
            question = f"Supprimer '{node['name']}' ?"
        if messagebox.askyesno("Confirmer la suppression", question, parent=self.window):
            self.current_node['children'].remove(node)   # retirer la référence
            node['parent'] = None
            self.load_directory()

    def run(self):
        self.window.mainloop()


if __name__ == "__main__":
    app = FileManager(build_sample_tree())
    app.run()
