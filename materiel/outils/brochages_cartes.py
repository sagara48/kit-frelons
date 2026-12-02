"""Brochages attendus des cartes (fiches techniques + firmware) -> verifier_brochages.py.
python3 brochages_cartes.py   (depuis n'importe ou)"""
import sys, os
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

CARTES = {}
def carte(nom, base, cpl):
    def deco(f): CARTES[nom] = (base, cpl, f); return f
    return deco

@carte("Toit chef", "toit_chef/gerber/toit_chef", "toit_chef/toit_chef_centroid.csv")
def chef(C):
    C.controler("U1", "E73", E73_ALIM)
    tp4056(C, "U2", u1("P1.11")); protection(C, "U3", "U4"); ldo(C, "U6")
    C.controler("U5", "SOIC8W", {"egal": [(4, "GND"), (8, "3V3"), (1, u1("P0.06")), (2, u1("P0.26")), (5, u1("P1.09")), (6, u1("P0.08"))]}, nom="W25Q32")
    gps(C, "U10", u1("P0.10"), u1("P1.06")); esd(C, "U16")
    C.controler("Q1", "SOT23", {"egal": [(2, ("U6", 1)), (3, ("U2", 5))], "diff": [(1, 2), (1, 3)]}, nom="AO3401A")

@carte("Portatif", "portatif/gerber/recepteur_v21", "portatif/recepteur_v21_centroid.csv")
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

@carte("Dos de l'ecran", "dos_ecran/gerber/dos_ecran", "dos_ecran/dos_ecran_centroid.csv")
def dos(C):
    C.controler("U1", "E73", E73_ALIM)
    e22(C, "U7", u1("P1.11"), u1("P1.10"), u1("P0.03"), u1("P0.28"), u1("P1.13"), u1("P0.02"), u1("P0.29"), u1("P0.31"))
    tp4056(C, "U2"); protection(C, "U3", "U4"); ldo(C, "U6")
    C.controler("U9", "SOT236", {"egal": [(2, "GND"), (4, u1("P0.09"))], "diff": [(1, 5), (1, "GND"), (3, "GND"), (5, "GND")]}, nom="SX1308")
    C.controler("Q1", "SOT23", {"egal": [(2, ("U6", 1)), (3, ("U2", 5))], "diff": [(1, 2), (1, 3)]}, nom="AO3401A")

@carte("Nacelle drone", "nacelle/gerber/nacelle_drone", "nacelle/nacelle_drone_centroid.csv")
def nacelle(C):
    C.controler("U1", "E73", {"egal": [(5, "GND"), (21, "GND"), (24, "GND")], "diff": [(19, "GND")]})
    e22(C, "U7", u1("P0.22"), u1("P0.24"), u1("P1.00"), u1("P1.02"), u1("P1.04"), u1("P1.06"), u1("P0.10"), u1("P0.13"))
    tp4056(C, "U2", u1("P0.28")); ldo(C, "U6")
    C.controler("Q2", "SOT23", {"egal": [(1, u1("P1.13")), (2, "3V3")], "diff": [(3, "GND"), (3, "3V3")]}, nom="AO3401A")
    gps(C, "U5", u1("P0.01"), u1("P0.00"), vcc=("Q2", 3))

# ecarts connus (materiel/BROCHAGE.md, controle du 2 decembre 2026) : le controle echoue seulement sur un ecart nouveau
CONNUS = {("Portatif", "U2"): "MIROIR",                 # TP4056 en miroir : ne pas monter U2 sur le portatif V2.1
          ("Toit chef", "U16"): "AMBIGU", ("Portatif", "U16"): "AMBIGU"}   # USBLC6 symetrique : sans consequence

if __name__ == "__main__":
    os.chdir(M); err = 0
    for nom, (base, cpl, f) in CARTES.items():
        C = Carte(base, cpl); f(C); print(nom); C.afficher()
        for ref, _, etat, _, _, _ in C.rapport:
            if etat != "OK" and CONNUS.get((nom, ref)) != etat:
                print(f"  -> ECART NOUVEAU : {nom} {ref} {etat}"); err += 1
    sys.exit(1 if err else 0)
