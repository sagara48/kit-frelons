"""Remplit la colonne « Customer Reply » d'un devis de composants PCBWay (fichier .xls) sans toucher au reste.

python3 repondre_pcbway.py devis.xls reponses.csv sortie.xls

reponses.csv : deux colonnes séparées par un point-virgule, « Designator;Reply » ; le repère est écrit comme dans le
devis (« R1,R2 ») ; une réponse qui contient un point-virgule se met entre guillemets.
Les colonnes sont retrouvées par leur titre (deuxième ligne du devis), parce que leur place change d'un devis à
l'autre : « *Designator », « Customer Reply » et, quand elle existe, « *PCBWay Note ». Les lignes à qui il faut
répondre sont celles qui portent une note de PCBWay. Le devis final (assemblage et circuits imprimés chiffrés) n'a plus
cette colonne : ce sont alors les lignes où PCBWay a écrit une référence d'achat (« *Actual Purchase Mfg Part # ») ou
un délai (« *Delivery Time »).
Le programme refuse d'écrire si un repère du CSV manque dans le devis ou si une de ces lignes reste sans réponse, puis
il relit sa sortie : seules les cellules de réponse doivent différer.
Mise en page : la colonne des réponses est élargie, ses cellules passent en retour à la ligne automatique et les lignes
des réponses longues sont agrandies, pour que tout le texte se lise sans cliquer dans la cellule (le devis d'origine a
des hauteurs de ligne fixes, et selon les devis des cellules sans retour à la ligne). Le reste du style est conservé.
Dépendances : xlrd, xlwt, xlutils (pip install xlrd xlwt xlutils).
"""
import csv
import sys
import textwrap
from copy import deepcopy

import xlrd
import xlwt
from xlutils.filter import XLRDReader, XLWTWriter, process

TITRES = {"repere": "*Designator", "reponse": "Customer Reply", "note": "*PCBWay Note",
          "achat": "*Actual Purchase Mfg Part #", "delai": "*Delivery Time"}
LARGEUR = 60                                           # largeur de la colonne des réponses, en caractères
INTERLIGNE = 15                                        # points par ligne de texte


def texte(v):
    return "" if v is None else str(v).strip()


def colonnes(entete):
    """Place de chaque colonne utile, None si le devis ne l'a pas ; un titre en double est refusé."""
    doubles = [t for t in TITRES.values() if entete.count(t) > 1]
    col = {nom: entete.index(titre) if titre in entete else None for nom, titre in TITRES.items()}
    if doubles or col["repere"] is None or col["reponse"] is None:
        sys.exit(f"titres du devis non reconnus (en double : {doubles}) : {entete}")
    return col


def a_question(feuille, r, col):
    """PCBWay attend-il une réponse sur cette ligne ?"""
    if col["note"] is not None:
        return bool(texte(feuille.cell_value(r, col["note"])))
    return any(col[k] is not None and texte(feuille.cell_value(r, col[k])) for k in ("achat", "delai"))


def repondre(devis, reponses_csv, sortie):
    with open(reponses_csv, encoding="utf-8", newline="") as f:
        lus = list(csv.DictReader(f, delimiter=";"))
    coupees = [r["Designator"] for r in lus if None in r or r.get("Reply") is None]
    if coupees:                                          # une réponse qui contient un point-virgule doit être entre guillemets
        sys.exit(f"réponses mal découpées (point-virgule sans guillemets ?) : {coupees}")
    reponses = {r["Designator"].strip(): r["Reply"].strip() for r in lus}
    if len(reponses) != len(lus) or not all(reponses.values()):
        sys.exit("réponses : un repère en double ou une réponse vide")
    lu = xlrd.open_workbook(devis, formatting_info=True)
    feuille = lu.sheet_by_index(0)
    col = colonnes([texte(v) for v in feuille.row_values(1)])
    c_repere, c_reponse = col["repere"], col["reponse"]
    lignes = {texte(feuille.cell_value(r, c_repere)): r for r in range(2, feuille.nrows) if texte(feuille.cell_value(r, c_repere))}
    inconnus = [k for k in reponses if k not in lignes]
    sans = [k for k, r in lignes.items() if a_question(feuille, r, col) and k not in reponses and not texte(feuille.cell_value(r, c_reponse))]
    if inconnus or sans:
        sys.exit(f"repères absents du devis : {inconnus} ; lignes de PCBWay sans réponse : {sans}")
    copieur = XLWTWriter()                               # copie du classeur, avec la table de ses styles
    process(XLRDReader(lu, "devis.xls"), copieur)
    ecrit, styles = copieur.output[0][1], copieur.style_list
    page = ecrit.get_sheet(0)
    for repere, reponse in reponses.items():
        r = lignes[repere]
        style = deepcopy(styles[feuille.cell_xf_index(r, c_reponse)])     # style de la cellule d'origine...
        style.alignment.wrap = xlwt.Alignment.WRAP_AT_RIGHT               # ... avec le retour à la ligne
        page.write(r, c_reponse, reponse, style)
        nb = sum(max(1, len(textwrap.wrap(l, LARGEUR - 8))) for l in reponse.split("\n"))
        rang = page.row(r)
        if nb > 1 and nb * INTERLIGNE * 20 + 80 > rang.height:              # hauteurs en vingtièmes de point
            rang.height_mismatch = True
            rang.height = nb * INTERLIGNE * 20 + 80
    page.col(c_reponse).width = 256 * LARGEUR
    ecrit.save(sortie)
    # relecture : seules les réponses changent
    relu = xlrd.open_workbook(sortie).sheet_by_index(0)

    def valeur(page_lue, r, c):                          # les cellules vides de fin de feuille ne sont pas réécrites
        return page_lue.cell_value(r, c) if r < page_lue.nrows and c < page_lue.ncols else ""

    ecarts = [(r, c) for r in range(max(feuille.nrows, relu.nrows)) for c in range(max(feuille.ncols, relu.ncols))
              if valeur(feuille, r, c) != valeur(relu, r, c) and not (c == c_reponse and r in lignes.values())]
    assert not ecarts, ecarts
    for repere, reponse in reponses.items():
        assert relu.cell_value(lignes[repere], c_reponse) == reponse
    return len(reponses), len(lignes)


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    n, total = repondre(*sys.argv[1:])
    print(f"{n} réponses écrites sur {total} lignes -> {sys.argv[3]}")
