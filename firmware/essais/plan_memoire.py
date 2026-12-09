#!/usr/bin/env python3
"""Plan de memoire fige des firmwares a chargeur de demarrage (chef, voie, portatif, nacelle, dos de l'ecran).

  plan_memoire.py PLAN_FIGE                       le plan du depot tient debout (essais sur ordinateur)
  plan_memoire.py PLAN_FIGE PLAN_OBTENU [PAQUET]  apres compilation : build/partitions.yml est le plan du depot, zone
                                                  pour zone, et l'image du paquet de mise a jour tient dans son
                                                  emplacement

Le plan ne doit jamais changer : MCUboot, qui le porte, n'est pas remplace par Bluetooth. Une image compilee avec
d'autres emplacements s'ecrirait ailleurs que la ou le chargeur la cherche, et ne s'installerait plus."""
import sys
import zipfile

import yaml

MEMOIRE = 0x100000        # nRF52840 : 1 Mo
PAGE = 0x1000             # page d'effacement
BOOT = 0xC000             # MCUboot : 48 ko, taille par defaut du SDK
ENTETE = 0x200            # en-tete MCUboot devant le programme
# L'echange des deux emplacements se fait page par page, en decalant d'abord le programme en service d'une page : il
# faut une page libre au bout de l'emplacement, plus la fin d'emplacement ou MCUboot note ou en est l'echange.
RESERVE = 2 * PAGE


def lire(chemin):
    with open(chemin) as f:
        plan = yaml.safe_load(f)
    if not isinstance(plan, dict):
        raise SystemExit(f"{chemin} : pas un plan de memoire")
    for nom, z in plan.items():
        if 'end_address' in z and int(z['end_address']) != int(z['address']) + int(z['size']):
            raise SystemExit(f"::error::{chemin} : zone {nom}, la fin n'est pas le debut plus la taille")
    return {nom: (int(z['address']), int(z['size']), z.get('region', 'flash_primary')) for nom, z in plan.items()}


def coherent(plan, chemin):
    """Le plan fige : zones attendues, bout a bout de 0 a 1 Mo, deux emplacements de meme taille."""
    fautes = []
    for nom in ('mcuboot', 'mcuboot_pad', 'mcuboot_primary', 'mcuboot_primary_app', 'app', 'mcuboot_secondary'):
        if nom not in plan:
            fautes.append(f"zone {nom} absente")
    if fautes:
        return fautes
    boot, pad, un, prog, app, deux = (plan[n] for n in ('mcuboot', 'mcuboot_pad', 'mcuboot_primary',
                                                        'mcuboot_primary_app', 'app', 'mcuboot_secondary'))
    if boot[:2] != (0, BOOT):
        fautes.append(f"MCUboot : {boot[0]:#x} + {boot[1]:#x}, attendu 0 + {BOOT:#x}")
    if un[0] != boot[0] + boot[1]:
        fautes.append("le programme en service ne suit pas MCUboot")
    if pad[:2] != (un[0], ENTETE):
        fautes.append("en-tete MCUboot : pas au debut de l'emplacement, ou pas 512 octets")
    if prog[:2] != (un[0] + ENTETE, un[1] - ENTETE) or app[:2] != prog[:2]:
        fautes.append("le programme n'occupe pas tout l'emplacement apres l'en-tete")
    if deux[0] != un[0] + un[1]:
        fautes.append("l'emplacement de l'image recue ne suit pas celui du programme")
    if deux[1] != un[1]:
        fautes.append("les deux emplacements n'ont pas la meme taille")
    for nom in ('mcuboot_primary', 'mcuboot_secondary'):
        if plan[nom][0] % PAGE or plan[nom][1] % PAGE:
            fautes.append(f"{nom} : pas aligne sur les pages de 4 ko")
    fin = deux[0] + deux[1]
    reglages = plan.get('settings_storage')
    if reglages:
        if reglages[0] != fin or reglages[0] % PAGE or reglages[1] % PAGE:
            fautes.append("les reglages ne suivent pas l'emplacement de l'image recue")
        fin = reglages[0] + reglages[1]
    if fin != MEMOIRE:
        fautes.append(f"le plan s'arrete a {fin:#x}, la memoire a {MEMOIRE:#x}")
    connues = {'mcuboot', 'mcuboot_pad', 'mcuboot_primary', 'mcuboot_primary_app', 'app', 'mcuboot_secondary',
               'settings_storage', 'sram_primary'}
    for nom in sorted(set(plan) - connues):
        fautes.append(f"zone inattendue : {nom}")
    return fautes


def compare(fige, obtenu):
    fautes = []
    for nom in sorted(set(fige) | set(obtenu)):
        a, b = fige.get(nom), obtenu.get(nom)
        if a is None:
            fautes.append(f"zone {nom} ({b[0]:#x} + {b[1]:#x}) calculee par la compilation, absente du plan fige")
        elif b is None:
            fautes.append(f"zone {nom} du plan fige, absente du plan obtenu")
        elif a != b:
            fautes.append(f"zone {nom} : {b[0]:#x} + {b[1]:#x} obtenu, {a[0]:#x} + {a[1]:#x} fige")
    return fautes


def image(paquet):
    """Taille de l'image signee du paquet de mise a jour (dfu_application.zip)."""
    with zipfile.ZipFile(paquet) as z:
        tailles = [i.file_size for i in z.infolist() if i.filename.endswith('.bin')]
    if len(tailles) != 1:
        raise SystemExit(f"{paquet} : {len(tailles)} image(s), une seule attendue")
    return tailles[0]


def main(argv):
    if len(argv) not in (2, 3, 4):
        raise SystemExit(__doc__)
    fige = lire(argv[1])
    fautes = coherent(fige, argv[1])
    if len(argv) >= 3:
        fautes += compare(fige, lire(argv[2]))
    place = fige['mcuboot_primary'][1] - RESERVE if 'mcuboot_primary' in fige else 0
    if len(argv) == 4 and place:
        taille = image(argv[3])
        part = 100 * taille / place
        print(f"image : {taille} octets sur {place} ({part:.0f} % de l'emplacement)")
        if taille > place:
            fautes.append(f"image de {taille} octets : plus que les {place} octets que l'echange permet")
        elif part > 95:
            print(f"::warning::{argv[3]} : image a {part:.0f} % de son emplacement, qui ne peut plus grandir")
    for f in fautes:
        print(f"::error::{argv[1]} : {f}")
    if fautes:
        return 1
    reglages = 'reglages %d ko' % (fige['settings_storage'][1] // 1024) if 'settings_storage' in fige else 'sans reglages'
    print(f"{argv[1]} : emplacements de {fige['mcuboot_primary'][1] // 1024} ko, {reglages}"
          + (" ; plan obtenu identique" if len(argv) >= 3 else ""))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
