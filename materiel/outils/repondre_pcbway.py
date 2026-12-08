"""Remplit la colonne « Customer Reply » d'un devis de composants PCBWay (fichier .xls) sans toucher au reste.

python3 repondre_pcbway.py devis.xls reponses.csv sortie.xls

reponses.csv : deux colonnes séparées par un point-virgule, « Designator;Reply » ; le repère est écrit comme dans le
devis (« R1,R2 ») ; une réponse qui contient un point-virgule se met entre guillemets. Le programme refuse d'écrire si un repère du CSV manque dans le devis ou si une ligne du devis qui
porte une note de PCBWay reste sans réponse, puis il relit sa sortie : seules les cellules de réponse doivent différer.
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

COL_REPERE, COL_NOTE, COL_REPONSE = 1, 14, 15          # *Designator, *PCBWay Note, Customer Reply
LARGEUR = 60                                           # largeur de la colonne des réponses, en caractères
INTERLIGNE = 15                                        # points par ligne de texte


def texte(v):
    return "" if v is None else str(v).strip()


def repondre(devis, reponses_csv, sortie):
    with open(reponses_csv, encoding="utf-8", newline="") as f:
        lus = list(csv.DictReader(f, delimiter=";"))
    coupees = [r["Designator"] for r in lus if None in r or r.get("Reply") is None]
    if coupees:                                          # une réponse qui contient un point-virgule doit être entre guillemets
        sys.exit(f"réponses mal découpées (point-virgule sans guillemets ?) : {coupees}")
    reponses = {r["Designator"].strip(): r["Reply"].strip() for r in lus}
    lu = xlrd.open_workbook(devis, formatting_info=True)
    feuille = lu.sheet_by_index(0)
    entete = [texte(v) for v in feuille.row_values(1)]
    assert entete[COL_REPERE] == "*Designator" and entete[COL_NOTE] == "*PCBWay Note" and entete[COL_REPONSE] == "Customer Reply", entete
    lignes = {texte(feuille.cell_value(r, COL_REPERE)): r for r in range(2, feuille.nrows) if texte(feuille.cell_value(r, COL_REPERE))}
    inconnus = [k for k in reponses if k not in lignes]
    sans = [k for k, r in lignes.items() if texte(feuille.cell_value(r, COL_NOTE)) and k not in reponses and not texte(feuille.cell_value(r, COL_REPONSE))]
    if inconnus or sans:
        sys.exit(f"repères absents du devis : {inconnus} ; notes de PCBWay sans réponse : {sans}")
    copieur = XLWTWriter()                               # copie du classeur, avec la table de ses styles
    process(XLRDReader(lu, "devis.xls"), copieur)
    ecrit, styles = copieur.output[0][1], copieur.style_list
    page = ecrit.get_sheet(0)
    for repere, reponse in reponses.items():
        r = lignes[repere]
        style = deepcopy(styles[feuille.cell_xf_index(r, COL_REPONSE)])   # style de la cellule d'origine...
        style.alignment.wrap = xlwt.Alignment.WRAP_AT_RIGHT               # ... avec le retour à la ligne
        page.write(r, COL_REPONSE, reponse, style)
        nb = sum(max(1, len(textwrap.wrap(l, LARGEUR - 8))) for l in reponse.split("\n"))
        rang = page.row(r)
        if nb > 1 and nb * INTERLIGNE * 20 + 80 > rang.height:              # hauteurs en vingtièmes de point
            rang.height_mismatch = True
            rang.height = nb * INTERLIGNE * 20 + 80
    page.col(COL_REPONSE).width = 256 * LARGEUR
    ecrit.save(sortie)
    # relecture : seules les réponses changent
    relu = xlrd.open_workbook(sortie).sheet_by_index(0)

    def valeur(page_lue, r, c):                          # les cellules vides de fin de feuille ne sont pas réécrites
        return page_lue.cell_value(r, c) if r < page_lue.nrows and c < page_lue.ncols else ""

    ecarts = [(r, c) for r in range(max(feuille.nrows, relu.nrows)) for c in range(max(feuille.ncols, relu.ncols))
              if valeur(feuille, r, c) != valeur(relu, r, c) and not (c == COL_REPONSE and r in lignes.values())]
    assert not ecarts, ecarts
    for repere, reponse in reponses.items():
        assert relu.cell_value(lignes[repere], COL_REPONSE) == reponse
    return len(reponses), len(lignes)


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    n, total = repondre(*sys.argv[1:])
    print(f"{n} réponses écrites sur {total} lignes -> {sys.argv[3]}")
