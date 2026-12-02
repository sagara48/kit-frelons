#!/bin/sh
# Verifie une copie des cles : compare leurs empreintes a celles de docs/CLES.md. N'affiche aucun secret.
# Usage : outils/verifier_cles.sh <dossier>   (frelons.jks + mdp.txt, et/ou frelons_mcuboot_p256.pem)
# Besoins : openssl ; keytool (Java) pour la cle de l'appli.
D="${1:-.}"
APK_ATTENDU="C0:4F:B2:FF:2A:AD:FC:F5:4E:A1:B4:04:18:01:E9:53:F6:3D:C2:EE:ED:04:42:BF:00:41:4E:C4:58:20:EB:5E"
MCU_ATTENDU="34e6281989234ebc02bdbba315edf6f9a081dd4ed2218e56e80573b4ca20551d"
ok=0
if [ -f "$D/frelons.jks" ]; then
  P=$(head -1 "$D/mdp.txt" 2>/dev/null | tr -d '\r\n' | sed 's/^[^:=]*[:=] *//')
  E=$(keytool -list -v -keystore "$D/frelons.jks" -storepass "$P" 2>/dev/null | sed -n 's/^[[:space:]]*SHA256: //p' | head -1)
  if [ "$E" = "$APK_ATTENDU" ]; then echo "Cle de l'appli : OK"; else echo "Cle de l'appli : DIFFERENTE ou mot de passe faux"; ok=1; fi
else echo "Cle de l'appli : frelons.jks absent"; ok=1; fi
if [ -f "$D/frelons_mcuboot_p256.pem" ]; then
  E=$(openssl pkey -in "$D/frelons_mcuboot_p256.pem" -pubout 2>/dev/null | openssl pkey -pubin -outform DER 2>/dev/null | sha256sum | cut -d' ' -f1)
  if [ "$E" = "$MCU_ATTENDU" ]; then echo "Cle des firmwares : OK"; else echo "Cle des firmwares : DIFFERENTE"; ok=1; fi
else echo "Cle des firmwares : frelons_mcuboot_p256.pem absent"; ok=1; fi
exit $ok
