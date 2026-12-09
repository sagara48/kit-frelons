#!/usr/bin/env python3
"""Programme un tag V4.2 au J-Link : firmware + numero + cle du kit dans l'UICR (CUSTOMER[0..8]).

    python3 programmer.py tag.hex 12            # demande le code du kit (rien n'est ecrit sur le disque)
    python3 programmer.py tag.hex 12 --sans-code

La cle = SHA-256("frelons-kit:" + code normalise), comme l'appli (appli/src/calc/hmac.ts) et l'ecran.
Necessite nrfjprog (nRF Command Line Tools) et un J-Link relie aux pastilles SWDIO / SWDCLK / GND / VDD du tag.

Le script commence par « nrfjprog --recover » : une puce neuve (nRF52820 revision 3) est livree avec l'acces de
programmation verrouille, et seul cet effacement complet l'ouvre. Sur un tag deja programme il efface tout de la meme
facon, ce que le script faisait deja.
"""
import argparse, getpass, hashlib, re, struct, subprocess, sys

UICR_CUSTOMER = 0x10001080

def nrfjprog(*a, essais=1):
    for n in range(essais):
        r = subprocess.run(["nrfjprog", "-f", "NRF52", *a], capture_output=True, text=True)
        if not r.returncode:
            return
    sys.exit(f"nrfjprog {' '.join(a)} : echec\n{r.stdout}{r.stderr}")

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("hex", help="firmware du tag (tag_x.y.z.hex)")
    p.add_argument("numero", type=int, help="numero du tag, 1 a 250")
    p.add_argument("--sans-code", action="store_true", help="tag sans code du kit (ordres non signes acceptes)")
    a = p.parse_args()
    if not 1 <= a.numero <= 250:
        sys.exit("numero du tag : 1 a 250")
    cle = None
    if not a.sans_code:
        code = re.sub(r"[^A-Za-z0-9]", "", getpass.getpass("Code du kit : ")).upper()
        if not code:
            sys.exit("code vide (utiliser --sans-code pour un tag sans code)")
        cle = hashlib.sha256(("frelons-kit:" + code).encode()).digest()
    print(f"Programmation du tag {a.numero}...")
    # Effacement complet par l'acces de secours : ouvre une puce neuve, verrouillee a la livraison. Deux essais : sur un
    # tag en marche, son chien de garde peut interrompre le premier (erratum 176 de la puce).
    nrfjprog("--recover", essais=2)
    nrfjprog("--program", a.hex, "--verify")
    nrfjprog("--memwr", hex(UICR_CUSTOMER), "--val", str(a.numero))
    if cle:
        for i, (w,) in enumerate(struct.iter_unpack("<I", cle)):
            nrfjprog("--memwr", hex(UICR_CUSTOMER + 4 * (i + 1)), "--val", str(w))
    nrfjprog("--reset")
    print(f"Tag {a.numero} programme" + (" avec le code du kit." if cle else " sans code."))

if __name__ == "__main__":
    main()
