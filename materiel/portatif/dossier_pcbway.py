"""Archives du portatif à envoyer à PCBWay : recepteur_v211_pcbway.zip et recepteur_v212_pcbway.zip.

Chaque archive contient la notice (README_v21x.txt, rangée sous le nom README.txt), les Gerber et perçages
(gerber_v21x/, rangés dans gerber/), la nomenclature et le fichier de placement, communs aux deux versions.
Dates fixes et ordre fixe : relancer le programme sans rien changer redonne les mêmes archives, à l'octet près.
Le programme relit ensuite chaque archive et la compare aux fichiers du dépôt.

python3 dossier_pcbway.py              ->   refait les deux archives, puis les relit
python3 dossier_pcbway.py --verifier   ->   relit seulement les archives du dépôt (contenu = fichiers du dépôt)
"""
import os
import sys
import zipfile

H = os.path.dirname(os.path.abspath(__file__))
DATE = (2026, 12, 7, 12, 0, 0)
VERSIONS = ("v211", "v212")


def contenu(v):
    """{nom dans l'archive: fichier du dépôt}"""
    c = {"README.txt": f"README_{v}.txt",
         f"recepteur_{v}_BOM_PCBWAY.csv": "recepteur_v21_BOM_PCBWAY.csv",
         f"recepteur_{v}_CPL_PCBWAY.csv": "recepteur_v21_CPL_PCBWAY.csv"}
    for f in sorted(os.listdir(os.path.join(H, f"gerber_{v}"))):
        c[f"gerber/{f}"] = f"gerber_{v}/{f}"
    return c


def chemin(v):
    return os.path.join(H, f"recepteur_{v}_pcbway.zip")


def archiver(v):
    sortie = chemin(v)
    c = contenu(v)
    assert sum(1 for n in c if n.startswith("gerber/")) == 12, sorted(c)
    notice = open(os.path.join(H, c["README.txt"]), encoding="utf-8").read()
    manquants = [n for n in c if n != "README.txt" and os.path.basename(n) not in notice]
    assert not manquants, f"fichiers absents de la notice {v} : {manquants}"
    with zipfile.ZipFile(sortie, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for nom in sorted(c):
            info = zipfile.ZipInfo(nom, date_time=DATE)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            with open(os.path.join(H, c[nom]), "rb") as f:
                z.writestr(info, f.read())


def relire(v):
    """L'archive contient exactement les fichiers attendus, identiques à ceux du dépôt."""
    sortie = chemin(v)
    c = contenu(v)
    with zipfile.ZipFile(sortie) as z:
        assert z.testzip() is None
        assert sorted(z.namelist()) == sorted(c), (v, sorted(set(z.namelist()) ^ set(c)))
        for nom in c:
            with open(os.path.join(H, c[nom]), "rb") as f:
                assert z.read(nom) == f.read(), f"{os.path.basename(sortie)} : {nom} diffère de {c[nom]}"
    return sortie, len(c), os.path.getsize(sortie)


if __name__ == "__main__":
    for v in VERSIONS:
        if "--verifier" not in sys.argv[1:]:
            archiver(v)
        sortie, n, taille = relire(v)
        print(f"{os.path.basename(sortie)} : {n} fichiers identiques à ceux du dépôt, {taille} octets")
