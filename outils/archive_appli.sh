#!/bin/sh
# Prepare projet.zip : l'archive du projet de l'appli que le depot Appli-frelon compile en APK.
#
# Contenu : les fichiers suivis par git du dossier appli/, a la revision donnee, avec des chemins relatifs a appli/.
# Rien d'autre : ni dependances, ni fichiers generes (la compilation les refait), ni cle.
#
# Usage : outils/archive_appli.sh [sortie.zip] [revision]
#   sortie.zip : par defaut projet.zip dans le dossier courant
#   revision   : par defaut origin/main (faire « git fetch » avant) ; la suite de la procedure est dans
#                docs/PUBLICATION.md, « Publier une nouvelle appli »
set -eu
sortie=${1:-projet.zip}
rev=${2:-origin/main}
case "$sortie" in /*) ;; *) sortie="$PWD/$sortie" ;; esac
cd "$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
git rev-parse --verify -q "$rev^{commit}" > /dev/null || { echo "revision inconnue : $rev" >&2; exit 1; }

rm -f "$sortie"
git archive --format=zip -9 -o "$sortie" "$rev:appli"

# l'archive doit contenir exactement les fichiers suivis, et aucun fichier de cle ou d'environnement (CLAUDE.md)
suivis=$(git ls-tree -r --name-only "$rev" -- appli | wc -l)
dedans=$(unzip -Z1 "$sortie" | grep -vc '/$')
if [ "$suivis" -ne "$dedans" ]; then echo "archive incomplete : $dedans fichiers pour $suivis suivis" >&2; exit 1; fi
if unzip -Z1 "$sortie" | grep -iE '\.(jks|p8|p12|pem|key|keystore|mobileprovision)$|(^|/)\.env'; then
	echo "fichier de cle ou d'environnement dans l'archive : a retirer du depot" >&2; exit 1
fi
for f in package.json package-lock.json app.json index.ts scripts/preparer.py scripts/test_calculs.ts; do
	unzip -Z1 "$sortie" | grep -qx "$f" || { echo "fichier attendu par la compilation absent : $f" >&2; exit 1; }
done
echo "$sortie : $dedans fichiers de appli/ a la revision $(git rev-parse --short "$rev")"
