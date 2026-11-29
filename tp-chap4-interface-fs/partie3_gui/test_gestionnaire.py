"""
Tests automatisés de la partie 3 (unittest).
Les boîtes de dialogue sont remplacées par des fonctions factices pour que les
tests tournent sans intervention.

Exécution : python3 -m unittest -v test_gestionnaire.py
(nécessite un affichage ; sous Linux sans écran : xvfb-run python3 -m unittest ...)
"""
import unittest
from unittest import mock

import gestionnaire_fichiers as gf


class TestGestionnaireFichiers(unittest.TestCase):

    def setUp(self):
        self.app = gf.FileManager(gf.build_sample_tree())
        self.app.window.withdraw()            # pas besoin d'afficher la fenêtre
        self.app.window.update()

    def tearDown(self):
        self.app.window.destroy()

    def item_named(self, name):
        for item_id, node in self.app.item_nodes.items():
            if node['name'] == name:
                return item_id
        self.fail(f"'{name}' absent de la liste")

    # --- Exercice 1 : double-clic -------------------------------------------
    def test_ex1_double_clic_dossier_entre_dedans(self):
        self.app.open_item(self.item_named("home"))
        self.assertEqual(self.app.get_current_path(), "/home")
        self.assertEqual(self.app.address_bar.get(), "/home")

    def test_ex1_double_clic_fichier_affiche_contenu(self):
        self.app.open_item(self.item_named("etc"))
        with mock.patch.object(gf.messagebox, "showinfo") as showinfo:
            self.app.open_item(self.item_named("config.txt"))
        titre, contenu = showinfo.call_args[0]
        self.assertEqual(titre, "Contenu de config.txt")
        self.assertIn("langue=fr", contenu)
        self.assertEqual(self.app.get_current_path(), "/etc")   # on ne change pas de dossier

    def test_ex1_evenement_double_clic_reel(self):
        self.app.window.deiconify()
        self.app.window.update()
        premiere_ligne = self.app.file_list.get_children()[0]
        x, y, _, _ = self.app.file_list.bbox(premiere_ligne, "Nom")
        for _ in range(2):                    # deux clics rapprochés = double-clic
            self.app.file_list.event_generate("<ButtonPress-1>", x=x + 5, y=y + 5)
            self.app.file_list.event_generate("<ButtonRelease-1>", x=x + 5, y=y + 5)
        self.app.window.update()
        self.assertEqual(self.app.get_current_path(), "/home")

    # --- Exercice 2 : bouton Remonter ---------------------------------------
    def test_ex2_remonter(self):
        self.app.open_item(self.item_named("home"))
        self.app.open_item(self.item_named("user"))
        self.app.up_button.invoke()
        self.assertEqual(self.app.get_current_path(), "/home")
        self.app.up_button.invoke()
        self.assertEqual(self.app.get_current_path(), "/")
        self.assertEqual(str(self.app.up_button["state"]), "disabled")   # rien au-dessus de /

    def test_ex2_remonter_depuis_la_racine(self):
        with mock.patch.object(gf.messagebox, "showinfo") as showinfo:
            self.app.go_up()
        showinfo.assert_called_once()
        self.assertEqual(self.app.get_current_path(), "/")

    # --- Exercice 3 : icônes ------------------------------------------------
    def test_ex3_icones_differentes(self):
        icone_dossier = self.app.file_list.item(self.item_named("home"), "image")
        icone_fichier_attendue = str(self.app.icons["file"])
        self.assertEqual(icone_dossier[0], str(self.app.icons["dir"]))
        self.assertNotEqual(str(self.app.icons["dir"]), icone_fichier_attendue)
        self.app.open_item(self.item_named("etc"))
        icone_fichier = self.app.file_list.item(self.item_named("config.txt"), "image")
        self.assertEqual(icone_fichier[0], icone_fichier_attendue)

    # --- Fonctions du squelette ---------------------------------------------
    def test_barre_adresse_chemin_absolu_et_relatif(self):
        self.app.address_bar.delete(0, "end")
        self.app.address_bar.insert(0, "/home/user/documents")
        self.app.navigate()
        self.assertEqual(self.app.get_current_path(), "/home/user/documents")
        self.app.address_bar.delete(0, "end")
        self.app.address_bar.insert(0, "../photos")
        self.app.navigate()
        self.assertEqual(self.app.get_current_path(), "/home/user/photos")

    def test_barre_adresse_chemin_inexistant(self):
        self.app.address_bar.delete(0, "end")
        self.app.address_bar.insert(0, "/nulle/part")
        with mock.patch.object(gf.messagebox, "showerror") as showerror:
            self.app.navigate()
        showerror.assert_called_once()
        self.assertEqual(self.app.address_bar.get(), "/")

    def test_creer_dossier_et_doublon(self):
        with mock.patch.object(gf.simpledialog, "askstring", return_value="projets"):
            self.app.create_folder()
        self.item_named("projets")
        with mock.patch.object(gf.simpledialog, "askstring", return_value="projets"), \
             mock.patch.object(gf.messagebox, "showerror") as showerror:
            self.app.create_folder()
        showerror.assert_called_once()
        noms = [n['name'] for n in self.app.current_node['children']]
        self.assertEqual(noms.count("projets"), 1)

    def test_creer_fichier_avec_contenu(self):
        with mock.patch.object(gf.simpledialog, "askstring", side_effect=["todo.txt", "Réviser"]):
            self.app.create_file()
        node = self.app.item_nodes[self.item_named("todo.txt")]
        self.assertEqual((node['type'], node['content']), ("file", "Réviser"))

    def test_supprimer(self):
        self.app.file_list.selection_set(self.item_named("etc"))
        with mock.patch.object(gf.messagebox, "askyesno", return_value=True):
            self.app.delete_item()
        noms = [n['name'] for n in self.app.current_node['children']]
        self.assertNotIn("etc", noms)


if __name__ == "__main__":
    unittest.main(verbosity=2)
