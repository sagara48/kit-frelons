"""Brochages attendus des cartes (fiches techniques + firmware) -> verifier_brochages.py.
python3 brochages_cartes.py   (depuis n'importe ou)"""
import sys, os, math
H = os.path.dirname(os.path.abspath(__file__)); M = os.path.join(H, "..")
sys.path.insert(0, H)
from verifier_brochages import Carte

# broches E73 (manuel Ebyte) pour les GPIO nRF52840 utilises par le firmware
E73 = {"P0.00": 11, "P0.01": 13, "P0.02": 7, "P0.03": 3, "P0.04": 18, "P0.05": 15, "P0.06": 14, "P0.07": 22, "P0.08": 16,
       "P0.09": 41, "P0.10": 43, "P0.12": 20, "P0.13": 33, "P0.15": 28, "P0.17": 30, "P0.18": 26, "P0.20": 32, "P0.22": 34,
       "P0.24": 35, "P0.26": 12, "P0.28": 4, "P0.29": 8, "P0.30": 10, "P0.31": 9, "P1.00": 36, "P1.02": 38, "P1.04": 40,
       "P1.06": 42, "P1.09": 17, "P1.10": 2, "P1.11": 1, "P1.13": 6}
def u1(pin): return ("U1", E73[pin])

E73_ALIM = {"egal": [(5, "GND"), (21, "GND"), (24, "GND"), (19, "3V3")], "diff": [(19, "GND")]}
def protection(C, u3, u4):
    C.controler(u3, "TSSOP8", {"egal": [(1, 8), (2, 3), (6, "GND"), (7, "GND")], "diff": [(1, 2), (4, 5)]}, nom="FS8205A")
    C.controler(u4, "SOT236", {"egal": [(1, (u3, 4)), (3, (u3, 5)), (6, (u3, 2))]}, nom="DW01A")
def ldo(C, ref, absent=()): C.controler(ref, "SOT235", {"egal": [(2, "GND"), (5, "3V3"), (1, 3)], "diff": [(1, "GND"), (1, 5)], "absent": list(absent)}, nom="ME6211")
def tp4056(C, ref, chrg=None):
    C.controler(ref, "ESOP8", {"egal": [(3, "GND"), ("EP", "GND"), (1, "GND"), (4, 8)] + ([(7, chrg)] if chrg else []),
                               "diff": [(4, 5), (5, "GND"), (4, "GND"), (2, "GND")]}, nom="TP4056")
def gps(C, ref, txd, rxd, vcc="3V3"):
    C.controler(ref, "LCC18", {"egal": [(1, "GND"), (10, "GND"), (12, "GND"), (2, txd), (3, rxd)] + ([(8, vcc)] if vcc else []),
                               "diff": [(11, "GND"), (8, "GND")]}, tol=0.45, nom="ATGM336H")
def esd(C, ref): C.controler(ref, "SOT236", {"egal": [(2, "GND"), (1, 6), (3, 4)], "diff": [(1, 3), (5, "GND")]}, nom="USBLC6-2SC6")
def e22(C, ref, nss, sck, mosi, miso, nrst, busy, dio1, rxen):
    C.controler(ref, "E22", {"egal": [(k, "GND") for k in (1, 2, 3, 4, 5, 10, 11, 12, 20, 22)] +
                             [(9, "3V3"), (19, nss), (18, sck), (17, mosi), (16, miso), (15, nrst), (14, busy), (13, dio1), (6, rxen)],
                             "diff": [(21, "GND")]}, tol=0.6, nom="E22-900M22S")

def bouton(C, ref):
    """Bouton 6 x 6 a quatre pattes (TS-1102S), entree d'un cote et masse de l'autre. Sur un bouton 6 x 6 ordinaire,
    les deux pattes face a face (de part et d'autre du corps) forment une meme borne. Rend :
      OK          le cablage marche quel que soit le sens des liaisons internes (pastilles utiles en diagonale) ;
      MEME COTE   il ne marche que si les deux pattes d'un meme cote forment une borne ; dans le cas ordinaire,
                  chaque borne relie l'entree a la masse et le bouton est vu enfonce en permanence ;
      FACE A FACE il ne marche que dans le cas ordinaire ;  INCOMPATIBLE  il ne marche dans aucun cas."""
    x0, y0, bas, rot = C.cpl[ref]
    P = sorted(C.pads[bas], key=lambda q: math.hypot(q[0] - x0, q[1] - y0))[:4]
    ex = max(q[0] for q in P) - min(q[0] for q in P); ey = max(q[1] for q in P) - min(q[1] for q in P)
    cote = (lambda q: q[0] > x0) if ex > ey else (lambda q: q[1] > y0)     # cote du corps d'ou sort la patte
    rang = (lambda q: q[1] > y0) if ex > ey else (lambda q: q[0] > x0)     # rang le long de ce cote
    libre = lambda q: sum(1 for qs in C.pads.values() for p in qs if p[3] == q[3]) == 1
    def marche(cle):                                                       # une borne = les pastilles de meme cle
        bornes = [{q[3] for q in P if cle(q) == v and not libre(q)} for v in (False, True)]
        return all(len(b) == 1 for b in bornes) and bornes[0] != bornes[1]
    face, meme = marche(rang), marche(cote)
    etat = "OK" if face and meme else "MEME COTE" if meme else "FACE A FACE" if face else "INCOMPATIBLE"
    detail = {"OK": "marche quel que soit le sens des liaisons internes",
              "MEME COTE": "enfonce en permanence si les pattes face a face sont reliees (cas ordinaire)",
              "FACE A FACE": "ne marche que si les pattes face a face sont reliees", "INCOMPATIBLE": "ne marche dans aucun cas"}[etat]
    C.rapport.append((ref, "TS-1102S", etat, [detail], rot, bas))
    return etat

CARTES = {}
def carte(nom, base, cpl):
    def deco(f): CARTES[nom] = (base, cpl, f); return f
    return deco

@carte("Toit chef V1.1", "toit_chef/gerber_v11/toit_chef_v11", "toit_chef/toit_chef_centroid.csv")
@carte("Toit chef", "toit_chef/gerber/toit_chef", "toit_chef/toit_chef_centroid.csv")
def chef(C):
    C.controler("U1", "E73", E73_ALIM)
    tp4056(C, "U2", u1("P1.11")); protection(C, "U3", "U4"); ldo(C, "U6")
    C.controler("U5", "SOIC8W", {"egal": [(4, "GND"), (8, "3V3"), (1, u1("P0.06")), (2, u1("P0.26")), (5, u1("P1.09")), (6, u1("P0.08"))]}, nom="W25Q32")
    gps(C, "U10", u1("P0.10"), u1("P1.06")); esd(C, "U16")
    C.controler("Q1", "SOT23", {"egal": [(2, ("U6", 1)), (3, ("U2", 5))], "diff": [(1, 2), (1, 3)]}, nom="AO3401A")
    bouton(C, "SW1")

@carte("Portatif V2.1.3", "portatif/gerber_v213/recepteur_v213", "portatif/recepteur_v21_centroid.csv")   # cuivre en pistes et pastilles
@carte("Portatif V2.1.2", "portatif/gerber_v212/recepteur_v212", "portatif/recepteur_v21_centroid.csv")
@carte("Portatif", "portatif/gerber_v211/recepteur_v211", "portatif/recepteur_v21_centroid.csv")
def portatif(C):
    C.controler("U1", "E73", E73_ALIM)
    tp4056(C, "U2", u1("P1.11")); protection(C, "U3", "U4"); ldo(C, "U5", absent=[4])
    C.controler("U6", "SOIC8W", {"egal": [(4, "GND"), (8, "3V3"), (2, u1("P0.26")), (5, u1("P1.04")), (6, u1("P1.02"))]}, nom="W25Q32")
    C.controler("U7", "LGA12", {"egal": [(6, "GND"), (8, "GND"), (9, "3V3"), (10, "3V3"), (3, "3V3"), (1, u1("P0.12")), (4, u1("P0.04"))],
                                "diff": [(5, "GND"), (5, "3V3")], "egal2": []}, tol=0.2, nom="IIS2MDC")
    C.controler("U8", "SOIC8", {"egal": [(4, "GND"), (5, u1("P0.04")), (6, u1("P0.12"))], "diff": [(8, "GND")]}, nom="PCF8563T")
    C.controler("U11", "DFN8", {"egal": [(4, "GND"), ("EP", "GND"), (7, u1("P0.12")), (8, u1("P0.04"))], "diff": [(3, "GND"), (2, "GND")]}, tol=0.2, nom="MAX17048")
    for ref, ctrl in (("U12", "P1.09"), ("U13", "P0.15"), ("U15", "P0.09")):
        C.controler(ref, "SC706", {"egal": [(2, "GND"), (4, u1(ctrl))], "diff": [(1, "GND"), (3, "GND"), (5, "GND"), (6, "GND")]}, tol=0.25, nom="PE4259")
    C.controler("U14", "DFN6", {"egal": [(2, "GND"), (5, "GND"), ("EP", "GND")], "diff": [(1, "GND"), (3, "GND"), (4, "GND"), (6, "GND")],
                                "vers": [(4, "L4"), (3, "L3"), (1, "R19"), (6, "FB1")]}, tol=0.2, nom="SKY65405-21")
    gps(C, "U10", u1("P0.10"), u1("P1.06"), vcc=None); esd(C, "U16")
    for q in ("Q1", "Q2"): C.controler(q, "SOT23", {"egal": [(2, "GND")], "diff": [(1, 3), (1, "GND"), (3, "GND")]}, nom="S8050")
    for sw in ("SW1", "SW2", "SW3", "SW4"): bouton(C, sw)

@carte("Dos de l'ecran V1.1", "dos_ecran/gerber_v11/dos_ecran_v11", "dos_ecran/dos_ecran_centroid.csv")
@carte("Dos de l'ecran", "dos_ecran/gerber/dos_ecran", "dos_ecran/dos_ecran_centroid.csv")
def dos(C):
    C.controler("U1", "E73", E73_ALIM)
    e22(C, "U7", u1("P1.11"), u1("P1.10"), u1("P0.03"), u1("P0.28"), u1("P1.13"), u1("P0.02"), u1("P0.29"), u1("P0.31"))
    tp4056(C, "U2"); protection(C, "U3", "U4"); ldo(C, "U6")
    C.controler("U9", "SOT236", {"egal": [(2, "GND"), (4, u1("P0.09"))], "diff": [(1, 5), (1, "GND"), (3, "GND"), (5, "GND")]}, nom="SX1308")
    C.controler("Q1", "SOT23", {"egal": [(2, ("U6", 1)), (3, ("U2", 5))], "diff": [(1, 2), (1, 3)]}, nom="AO3401A")
    bouton(C, "SW1")

@carte("Nacelle drone", "nacelle/gerber/nacelle_drone", "nacelle/nacelle_drone_centroid.csv")
def nacelle(C):
    C.controler("U1", "E73", {"egal": [(5, "GND"), (21, "GND"), (24, "GND")], "diff": [(19, "GND")]})
    e22(C, "U7", u1("P0.22"), u1("P0.24"), u1("P1.00"), u1("P1.02"), u1("P1.04"), u1("P1.06"), u1("P0.10"), u1("P0.13"))
    tp4056(C, "U2", u1("P0.28")); ldo(C, "U6")
    C.controler("Q2", "SOT23", {"egal": [(1, u1("P1.13")), (2, "3V3")], "diff": [(3, "GND"), (3, "3V3")]}, nom="AO3401A")
    gps(C, "U5", u1("P0.01"), u1("P0.00"), vcc=("Q2", 3))
    bouton(C, "SW1")

# ecarts connus (materiel/BROCHAGE.md, controle du 2 decembre 2026) : le controle echoue seulement sur un ecart nouveau
CONNUS = {(c, "U16"): "AMBIGU" for c in ("Toit chef", "Toit chef V1.1", "Portatif", "Portatif V2.1.2", "Portatif V2.1.3")}   # USBLC6 symetrique : sans consequence
# boutons TS-1102S, controle du 7 decembre 2026 : entree et masse chacune sur les deux pastilles d'un meme cote (BROCHAGE.md).
# Corrige par coupe du cuivre sur le portatif V2.1.2, le dos de l'ecran V1.1 et le toit chef V1.1 : ces cartes rendent OK.
CONNUS.update({(c, sw): "MEME COTE" for c, sws in (("Toit chef", ["SW1"]), ("Portatif", ["SW1", "SW2", "SW3", "SW4"]),
                                                  ("Dos de l'ecran", ["SW1"]), ("Nacelle drone", ["SW1"])) for sw in sws})

def xc6206(C, ref): C.controler(ref, "SOT23", {"egal": [(1, "GND")], "diff": [(2, "GND"), (3, "GND"), (2, 3)]}, nom="XC6206")

@carte("Chargeur 6 places (rev2 livree)", "chargeur6v3/gerber_rev2/chargeur6v3", "chargeur6v3/chargeur6v3_CPL_PCBWAY.csv")
def chargeur(C, rev21=False):
    C.masse_par("P2")
    xc6206(C, "U1"); xc6206(C, "U2")
    C.controler("D1", "SOT23", {"egal": [(3, ("U1", 3)), (1, ("U2", 3))], "seul": [2]}, nom="BAT54")
    mesures = {20: "P1", 1: "P4", 2: "P7", 3: "P10", 5: "P13", 6: "P16"}          # PD3 PD4 PD5 PD6 PA1 PA2
    # LED : PC7 PC6 PC5 PC4 PC3 PC0 -> RL1..RL6 verifie piste par piste le 2 decembre 2026 (rangees de RL1..RL6)
    C.controler("U3", "TSSOP20", {"egal": [(7, "GND"), (9, ("U2", 2))],
                                  "vers": list(mesures.items()) + [(11, "J2"), (12, "J2"), (18, "J3")],
                                  "diff": [(5, 6)] if rev21 else []}, nom="CH32V003F4P6")

@carte("Chargeur 6 places (rev2.1)", "chargeur6v3/gerber_rev2.1/chargeur6v3", "chargeur6v3/chargeur6v3_CPL_PCBWAY.csv")
def chargeur21(C): chargeur(C, rev21=True)

def prog(C, gnd_j2=True):
    C.masse_par("P2")
    xc6206(C, "U1")
    C.controler("D1", "SOT23", {"egal": [(3, ("U1", 3))], "vers": [(1, "R5")], "seul": [2]}, nom="BAT54")
    C.controler("J2", "CORTEX10", {"egal": [(1, ("U1", 2))] + ([(3, "GND"), (5, "GND"), (9, "GND")] if gnd_j2 else []),
                                   "diff": [(2, "GND"), (4, "GND"), (2, 4)], "vers": [(2, "P3"), (4, "P4")]}, tol=0.4, nom="Cortex 10 pts")

# rev2 livree : masses 3, 5, 9 de J2 seulement tangentes a leurs vias (defaut connu, BROCHAGE.md) -> non exigees ici
@carte("Platine de programmation (rev2 livree)", "programmation/gerber_rev2/prog", "programmation/prog_CPL_PCBWAY.csv")
def prog2(C): prog(C, gnd_j2=False)

@carte("Platine de programmation (rev2.1)", "programmation/gerber_rev2.1/prog", "programmation/prog_CPL_PCBWAY.csv")
def prog21(C): prog(C)

# J2 en miroir en rev2 et rev2.1 (constate le 13 decembre 2026, BROCHAGE.md) ; rev2.2 : rangees de signaux echangees
# (prog_rev22.py). Modele CORTEX10 vu de dessus : impaires sur la rangee du bas, broche 1 a gauche.
CONNUS.update({("Platine de programmation (rev2 livree)", "J2"): "MIROIR", ("Platine de programmation (rev2.1)", "J2"): "MIROIR"})

@carte("Platine de programmation (rev2.2)", "programmation/gerber_rev2.2/prog", "programmation/prog_CPL_PCBWAY.csv")
def prog22(C): prog(C)

@carte("Voie", "toit_voie/gerber/toit_voie", "toit_voie/toit_voie_CPL_PCBWAY.csv")
def voie(C):
    C.controler("U1", "E73", E73_ALIM)
    ldo(C, "U2")
    C.controler("U3", "DFN6", {"egal": [(2, "GND"), (5, "GND"), ("EP", "GND")], "diff": [(1, "GND"), (3, "GND"), (4, "GND"), (6, "GND")],
                               "vers": [(4, "L4"), (3, "L3"), (1, "R2"), (6, "FB1")]}, tol=0.2, nom="SKY65405-21")

if __name__ == "__main__":
    os.chdir(M); err = 0
    for nom, (base, cpl, f) in CARTES.items():
        C = Carte(base, cpl); f(C); print(nom); C.afficher()
        for ref, _, etat, _, _, _ in C.rapport:
            if etat != "OK" and CONNUS.get((nom, ref)) != etat:
                print(f"  -> ECART NOUVEAU : {nom} {ref} {etat}"); err += 1
    sys.exit(1 if err else 0)
