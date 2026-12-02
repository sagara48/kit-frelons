"""Extrait des firmwares (toit = chef, portatif = rx_v2) toutes les lignes envoyees au telephone et les commandes reconnues,
pour le controle de compatibilite avec l'appli (appli/scripts/test_protocoles.ts).

Chaque ligne envoyee devient un echantillon : chaque champ numerique recoit une valeur distincte (1000 + rang), si bien que
l'essai cote appli retrouve de quel argument du firmware vient chaque champ lu (ex. R : la latitude doit venir de « lat »).
Sortie : JSON sur la sortie standard (ou dans le fichier donne en argument)."""
import json, re, sys
from pathlib import Path

RACINE = Path(__file__).resolve().parents[2]          # firmware/
SOURCES = {"toit": RACINE / "chef" / "src", "portatif": RACINE / "rx_v2" / "src"}
CONV = re.compile(r"%[-+ #0]*\d*(?:\.\d+)?(?:hh|h|ll|l|z)?([diufsxc%])")
# appels qui envoient au telephone : lien_printf("...", ...) ; snprintf(buf, taille, "X,...", ...) pour la ligne R
APPEL = re.compile(r"\b(lien_printf|snprintf)\s*\(")


def lire_appel(txt, i):
    """renvoie la liste des arguments (texte C) de l'appel dont la parenthese ouvrante est en i"""
    prof, deb, args, j, chaine = 0, i + 1, [], i, False
    while j < len(txt):
        ch = txt[j]
        if chaine:
            if ch == "\\": j += 2; continue
            if ch == '"': chaine = False
        elif ch == '"': chaine = True
        elif ch in "([{": prof += 1
        elif ch in ")]}":
            prof -= 1
            if prof == 0: args.append(txt[deb:j].strip()); return args, j
        elif ch == "," and prof == 1: args.append(txt[deb:j].strip()); deb = j + 1
        j += 1
    return None, j


def chaine_c(expr):
    """concatene les litteraux "..." d'une expression C (format reparti sur plusieurs lignes)"""
    parts = re.findall(r'"((?:[^"\\]|\\.)*)"', expr)
    if not parts or re.sub(r'"((?:[^"\\]|\\.)*)"', "", expr).strip(): return None
    return bytes("".join(parts), "utf-8").decode("unicode_escape")


def valeur(spec, arg, rang):
    if spec in "diuxc": return str(1000 + rang)
    if spec == "f": return str(1000 + rang)
    # %s : litteral de l'expression (ternaire), version, sinon un nombre (arguments de commande, textes libres)
    lit = re.findall(r'"([^"]*)"', arg)
    if lit: return lit[0]
    if "version" in arg: return "1.5.0"
    if "ORDRE" in arg: return "ping"
    return str(1000 + rang)


def extraire(appareil, dossier):
    lignes, commandes = [], set()
    for f in sorted(dossier.glob("*.c")):
        txt = f.read_text(encoding="utf-8", errors="replace")
        if f.name == "commandes.c":
            commandes |= set(re.findall(r'str(?:n)?cmp\s*\(\s*\w+(?:\[\d+\])?\s*,\s*"([a-z0-9]+)"', txt))
        for m in APPEL.finditer(txt):
            args, fin = lire_appel(txt, m.end() - 1)
            if not args: continue
            if m.group(1) == "snprintf":
                if len(args) < 3: continue
                args = args[2:]
            fmt = chaine_c(args[0])
            if fmt is None or fmt == "%s": continue
            if appareil == "toit" and not re.match(r"^[A-Z],", fmt): continue
            if appareil == "portatif" and not fmt.startswith("{"): continue
            specs = [s for s in CONV.findall(fmt) if s != "%"]
            vals = [valeur(s, a, k) for k, (s, a) in enumerate(zip(specs, args[1:]))]
            if len(vals) != len(specs): continue
            it = iter(vals)
            ech = CONV.sub(lambda mm: "%" if mm.group(1) == "%" else next(it), fmt)
            n = txt.count("\n", 0, m.start()) + 1
            lignes.append({"appareil": appareil, "source": f"{dossier.parent.name}/src/{f.name}:{n}", "format": fmt,
                           "args": args[1:], "echantillon": ech})
    return lignes, sorted(commandes)


def main():
    res = {"lignes": [], "commandes": {}}
    for app, d in SOURCES.items():
        l, c = extraire(app, d)
        res["lignes"] += l; res["commandes"][app] = c
    out = json.dumps(res, ensure_ascii=False, indent=1)
    if len(sys.argv) > 1: Path(sys.argv[1]).write_text(out, encoding="utf-8")
    else: print(out)


if __name__ == "__main__":
    main()
