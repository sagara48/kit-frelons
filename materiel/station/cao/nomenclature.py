"""Nomenclature des pièces à fabriquer : `python3 nomenclature.py` écrit ../NOMENCLATURE.md à partir de ../bilan.json.

Lancer d'abord `python3 station.py`, qui calcule le bilan et écrit les fichiers de fabrication.
"""
import json
import os

ICI = os.path.dirname(os.path.abspath(__file__))
RACINE = os.path.dirname(ICI)

# face posée sur le plateau de l'imprimante, et supports éventuels
POSE = dict(
    gousset_portique=("à plat", "non"),
    poulie_fixe=("collier à plat, dents vers le bas (pièce retournée)", "non"),
    bague_basse=("grand diamètre à plat", "non"),
    bague_haute=("à plat", "non"),
    cage_palier=("collerette à plat", "non"),
    support_moteur=("table à plat (pièce retournée)", "non"),
    butee_poteau=("sur le flanc (le profil en L à plat)", "non"),
    butee_coulisseau=("bloc à plat, pion vers le haut", "non"),
    porte_capteur=("face du dessus à plat", "non"),
    nacelle_corps=("fond à plat, ouverture vers le haut", "non"),
    nacelle_capot_g=("visière vers le haut", "sous le rebord (2 mm)"),
    nacelle_capot_t=("visière vers le haut", "sous le rebord (2 mm)"),
    nacelle_chape=("semelle à plat", "non"),
    passe_cables_a=("à plat", "non"),
    passe_cables_b=("à plat", "non"),
    support_casquette=("sur le flanc", "non"),
    platine_electronique=("à plat, plots vers le haut", "non"),
    colonne_appat=("debout", "non"),
    cale_distributeur=("à plat", "non"),
    chariot_camera=("à plat", "non"),
    boitier_camera=("fond à plat", "sous les deux oreilles"),
    pince_tige=("à plat", "non"),
    jupe_cage=("debout, anneau du bas à plat", "sous les paliers du haut et la patte"),
    support_servo=("sur le flanc", "non"),
    manivelle=("à plat", "non"),
    biellette=("à plat", "non"),
    platine_antenne=("à plat", "non"),
    boitier_veille=("manchon vers le bas", "sous la cuvette ronde"),
    bague_dome=("à plat", "non"),
    attache_cable=("à plat", "non"),
    boitier_bouton=("ouverture vers le haut", "non"),
)


def nombre(x):
    return f"{x:g}".replace(".", ",")


def ecrit():
    with open(os.path.join(RACINE, "bilan.json")) as f:
        bilan = json.load(f)
    pieces = bilan["pieces"]
    usinees = [p for p in pieces if p["sorte"] == "usinée"]
    imprimees = [p for p in pieces if p["sorte"] == "imprimée"]
    t = ["# Station de rucher — pièces à fabriquer", "",
         "Fichier écrit par `cao/nomenclature.py` à partir du modèle : ne pas le corriger à la main.", "",
         "## Plaques à usiner (dossier `dxf/`)", "",
         "Contreplaqué bouleau filmé de 18 mm (les sept plaques tiennent dans un demi-panneau de 1250 x 1250 mm), sauf le plafond de la cage en",
         "polycarbonate de 3 mm. Origine des DXF : l'axe de rotation de la station ; X vers l'avant.", "",
         "| Plaque | Matière | Encombrement (mm) | Masse | Rôle |", "|---|---|---|---|---|"]
    for p in usinees:
        d = p["dimensions"]
        matiere = "contreplaqué 18" if p["matiere"] == "cp" else "polycarbonate 3"
        masse = f"{p['masse_g'] / 1000:.2f}".replace(".", ",")
        t.append(f"| `{p['nom']}` | {matiere} | {d[0]:.0f} x {d[1]:.0f} | {masse} kg | {p['role']} |")
    t += ["", "Calques des DXF : `CONTOUR`, `PERCAGE_D…` (débouchant, un calque par diamètre), `BORGNE_D…_PROF…` (borgne, percé par le",
          "dessus), `LUMIERE`, `A_VERIFIER_D…` (à ne percer qu'après avoir mesuré la pièce du commerce), `TEXTE`.", ""]
    for p in usinees:
        t += [f"### `{p['nom']}`", "", "| X | Y | Ø | Profondeur | Pour |", "|---|---|---|---|---|"]
        for h in p["percages"]:
            prof = "débouchant" if h["profondeur"] is None else f"borgne {nombre(h['profondeur'])}"
            t.append(f"| {nombre(h['x'])} | {nombre(h['y'])} | {nombre(h['d'])} | {prof} | {h['quoi']} |")
        for h in p["a_verifier"]:
            t.append(f"| {nombre(h['x'])} | {nombre(h['y'])} | {nombre(h['d'])} | **à vérifier** | {h['quoi']} |")
        t.append("")
    total = sum(p["masse_g"] * p["quantite"] for p in imprimees)
    nb = sum(p["quantite"] for p in imprimees)
    t += ["## Pièces à imprimer (dossiers `stl/` et `step/`)", "",
          f"{len(imprimees)} modèles, {nb} pièces, environ {total:.0f} g d'ASA clair (blanc ou gris clair : il chauffe moins au soleil).",
          "Réglages : buse de 0,4 mm, couches de 0,2 mm, 4 parois, remplissage de 25 %. La poulie fixe gagne à être imprimée en",
          "couches de 0,12 mm. Les masses supposent ces réglages.", "",
          "| Pièce | Qté | Encombrement (mm) | Masse l'une | Pose sur le plateau | Supports | Rôle |", "|---|---|---|---|---|---|---|"]
    for p in imprimees:
        d = p["dimensions"]
        pose, supports = POSE[p["nom"]]
        t.append(f"| `{p['nom']}` | {p['quantite']} | {d[0]:.0f} x {d[1]:.0f} x {d[2]:.0f} | {p['masse_g']:.0f} g | {pose} | {supports} | {p['role']} |")
    t += ["", "`jupe_cage` et `poulie_fixe` n'ont pas de fichier STEP (plusieurs mégaoctets chacun) : le STL suffit à l'impression, et",
          "`python3 station.py` les régénère.", ""]
    with open(os.path.join(RACINE, "NOMENCLATURE.md"), "w") as f:
        f.write("\n".join(t))
    print("écrit", os.path.join(RACINE, "NOMENCLATURE.md"))


if __name__ == "__main__":
    ecrit()
