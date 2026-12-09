"""Archives à envoyer à PCBWay pour les cartes corrigées : portatif V2.1.1, V2.1.2 et V2.1.3, dos de l'écran V1.1, toit chef V1.1.

Chaque archive contient la notice de la version (rangée sous le nom README.txt), ses Gerber et perçages (rangés dans
gerber/), la nomenclature et le fichier de placement de la carte.
Dates fixes et ordre fixe : relancer le programme sans rien changer redonne les mêmes archives, à l'octet près.
Le programme relit ensuite chaque archive et la compare aux fichiers du dépôt.

python3 dossier_pcbway.py              ->   refait les archives, puis les relit
python3 dossier_pcbway.py --verifier   ->   relit seulement les archives du dépôt (contenu = fichiers du dépôt)
"""
import os
import sys
import zipfile

M = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))          # dossier materiel/
DATE = (2026, 12, 7, 12, 0, 0)

# archive : notice, dossier des Gerber, nombre de fichiers Gerber et perçages attendu,
#           (nom dans l'archive, fichier du dépôt) pour la nomenclature puis pour le placement
ARCHIVES = {
    "portatif/recepteur_v211_pcbway.zip": dict(
        notice="portatif/README_v211.txt", gerber="portatif/gerber_v211", n=12,
        bom=("recepteur_v211_BOM_PCBWAY.csv", "portatif/recepteur_v21_BOM_PCBWAY.csv"),
        cpl=("recepteur_v211_CPL_PCBWAY.csv", "portatif/recepteur_v21_CPL_PCBWAY.csv")),
    "portatif/recepteur_v212_pcbway.zip": dict(
        notice="portatif/README_v212.txt", gerber="portatif/gerber_v212", n=12,
        bom=("recepteur_v212_BOM_PCBWAY.csv", "portatif/recepteur_v21_BOM_PCBWAY.csv"),
        cpl=("recepteur_v212_CPL_PCBWAY.csv", "portatif/recepteur_v21_CPL_PCBWAY.csv")),
    "portatif/recepteur_v213_pcbway.zip": dict(                           # cuivre en pistes et pastilles (outils/pistes_pastilles.py)
        notice="portatif/README_v213.txt", gerber="portatif/gerber_v213", n=12, date=(2026, 12, 9, 12, 0, 0),
        bom=("recepteur_v213_BOM_PCBWAY.csv", "portatif/recepteur_v21_BOM_PCBWAY.csv"),
        cpl=("recepteur_v213_CPL_PCBWAY.csv", "portatif/recepteur_v21_CPL_PCBWAY.csv")),
    "dos_ecran/dos_ecran_v11_pcbway.zip": dict(
        notice="dos_ecran/README_v11.txt", gerber="dos_ecran/gerber_v11", n=13,
        bom=("dos_ecran_v11_BOM_PCBWAY.csv", "dos_ecran/dos_ecran_BOM.csv"),
        cpl=("dos_ecran_v11_CPL_PCBWAY.csv", "dos_ecran/dos_ecran_centroid.csv")),
    "toit_chef/toit_chef_v11_pcbway.zip": dict(
        notice="toit_chef/README_v11.txt", gerber="toit_chef/gerber_v11", n=12,
        bom=("toit_chef_v11_BOM_PCBWAY.csv", "toit_chef/toit_chef_BOM.csv"),
        cpl=("toit_chef_v11_CPL_PCBWAY.csv", "toit_chef/toit_chef_centroid.csv")),
}


def contenu(a):
    """{nom dans l'archive: fichier du dépôt, à partir de materiel/}"""
    c = {"README.txt": a["notice"], a["bom"][0]: a["bom"][1], a["cpl"][0]: a["cpl"][1]}
    for f in sorted(os.listdir(os.path.join(M, a["gerber"]))):
        c[f"gerber/{f}"] = f"{a['gerber']}/{f}"
    return c


def archiver(nom):
    a = ARCHIVES[nom]
    c = contenu(a)
    assert sum(1 for n in c if n.startswith("gerber/")) == a["n"], sorted(c)
    notice = open(os.path.join(M, a["notice"]), encoding="utf-8").read()
    manquants = [n for n in c if n != "README.txt" and os.path.basename(n) not in notice]
    assert not manquants, f"fichiers absents de la notice de {nom} : {manquants}"
    with zipfile.ZipFile(os.path.join(M, nom), "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for n in sorted(c):
            info = zipfile.ZipInfo(n, date_time=a.get("date", DATE))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            with open(os.path.join(M, c[n]), "rb") as f:
                z.writestr(info, f.read())


def relire(nom):
    """L'archive contient exactement les fichiers attendus, identiques à ceux du dépôt."""
    c = contenu(ARCHIVES[nom])
    with zipfile.ZipFile(os.path.join(M, nom)) as z:
        assert z.testzip() is None
        assert sorted(z.namelist()) == sorted(c), (nom, sorted(set(z.namelist()) ^ set(c)))
        for n in c:
            with open(os.path.join(M, c[n]), "rb") as f:
                assert z.read(n) == f.read(), f"{nom} : {n} diffère de {c[n]}"
    return len(c), os.path.getsize(os.path.join(M, nom))


if __name__ == "__main__":
    for nom in ARCHIVES:
        if "--verifier" not in sys.argv[1:]:
            archiver(nom)
        n, taille = relire(nom)
        print(f"{nom} : {n} fichiers identiques à ceux du dépôt, {taille} octets")
