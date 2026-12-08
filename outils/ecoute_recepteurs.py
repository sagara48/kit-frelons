#!/usr/bin/env python3
"""Combien de trames de tag un recepteur entend-il selon son reglage d'ecoute ?

Calcul d'appui de docs/AMELIORATIONS.md (« Firmwares »). Rien n'est mesure : c'est le modele du controleur Bluetooth
Nordic tel que sa documentation le decrit, a confirmer sur les cartes avec l'emetteur d'essai.
« Versions publiees » : toit 1.8.0, voies 2.2.0, portatif 1.8.0, nacelle 1.2.0 (ecoute double).
Versions suivantes (toit 1.9.0, voies 2.3.0, portatif 1.9.0, nacelle 1.3.0 ; ECOUTE_CODEE a 0 dans
firmware/commun/include/ecoute.h) : « 1M seul, continu » sur le portatif et la nacelle, « 1M seul, canal au top » sur
le toit. Le canal impose n'a pas ete retenu pour un recepteur seul : il ne change presque rien (lignes « canal
impose »).

Modele du recepteur (controleur Nordic, nRF Connect SDK 3.1.0) :
  - l'ecoute est decoupee en intervalles (60 ms dans tous les firmwares du kit) ; le canal d'annonce change a chaque
    intervalle (37, 38, 39, 37...) sauf si le firmware en impose un (toit : le meme pendant 1 s) ;
  - ecoute « double » (1M + PHY codee) : une fenetre par format dans chaque intervalle. Les firmwares demandent 50 ou
    60 ms par fenetre, soit plus que l'intervalle : le controleur raccourcit les fenetres pour que leur somme tienne
    dans l'intervalle (journal des changements du controleur, version 2.7.0). HYPOTHESE : partage egal, 30 ms chacune ;
  - ecoute 1M seule : une fenetre de la duree demandee (50 ms aujourd'hui, 60 ms = continue).

Modele du tag :
  - firmware 5 : toutes les 500 ms (+ 0 a 10 ms au hasard), 3 paquets a la suite sur les canaux 37, 38, 39 ;
  - firmware 6 (firmware/tag, 6.0.0) : cycle de 500 ms, canal 37 a 0 ms, 38 a 167 ms, 39 a 333 ms ;
  - « canal unique » (propose, pas ecrit) : rythme du firmware 6, les 3 paquets sur le meme canal.

Usage : python3 outils/ecoute_recepteurs.py
"""
import random

T = 60.0                      # intervalle d'ecoute (ms)
PAQUET = 0.4                  # duree d'un paquet 1M (ms) : il doit tenir dans la fenetre
CYCLE = 500.0
DERIVE = 300e-6               # ecart d'horloge entre le tag et le recepteur (oscillateur RC du tag) : sans lui, les
                              # periodes (500, 60, 1000 ms) tomberaient toujours sur les memes phases


def paquets(tag, duree_ms, rng, canal_unique=37):
    """Liste (instant, canal, numero de trame) des paquets emis."""
    out, t, n = [], rng.uniform(0, CYCLE), 0
    while t < duree_ms:
        if tag == 5:
            d = rng.uniform(0, 10)
            out += [(t + d + 0.5 * k, 37 + k, n) for k in range(3)]
        elif tag == 6:
            out += [(t + CYCLE * k / 3, 37 + k, n) for k in range(3)]
        else:                                                   # canal unique
            out += [(t + CYCLE * k / 3, canal_unique, n) for k in range(3)]
        t += CYCLE * (1 + DERIVE)
        n += 1
    return out


def entendu(t, canal, phase, fenetre, canal_fixe=None, tourne_ms=None):
    """Le paquet (t, canal) tombe-t-il dans la fenetre 1M d'un recepteur ?"""
    x = t - phase
    k = int(x // T)
    if canal_fixe is not None:
        c = canal_fixe
    elif tourne_ms:                                             # toit : meme canal pendant tourne_ms
        c = 37 + int(t // tourne_ms) % 3
    else:
        c = 37 + k % 3
    return c == canal and (x - k * T) + PAQUET <= fenetre


def recepteur_seul(tag, fenetre, canal_fixe=None, tourne_ms=None, duree_s=20000, graine=1):
    """Portatif, nacelle : trames entendues par seconde, part des cycles de 500 ms entendus, trous de plus de 1,2 s.
    tourne_ms : canal impose, change a ce rythme (1 s dans les firmwares) ; sinon canal change a chaque intervalle."""
    rng = random.Random(graine)
    P = paquets(tag, duree_s * 1000.0, rng, canal_fixe or 37)
    phase = rng.uniform(0, T)
    vus = [(t, n) for t, c, n in P if entendu(t, c, phase, fenetre, canal_fixe, tourne_ms)]
    cycles = len({n for _, n in vus})
    total = P[-1][2] + 1
    instants = sorted(t for t, _ in vus)
    trous = sum(1 for a, b in zip(instants, instants[1:]) if b - a > 1200)
    return len(vus) / duree_s, 100.0 * cycles / total, 60.0 * trous / duree_s


def toit(tag, fenetre, retard_max=200.0, secondes=20000, graine=2):
    """4 voies sur le meme canal pendant 1 s, chacune avec sa propre phase d'ecoute (retiree a chaque seconde).
    retard_max : une voie applique le changement de canal au tour suivant de sa boucle principale (200 ms dans le
    firmware 2.2.0), donc 0 a 200 ms apres l'ordre du chef ; en attendant elle ecoute encore l'ancien canal."""
    rng = random.Random(graine)
    P = paquets(tag, secondes * 1000.0, rng)
    par_seconde = {}
    for t, c, n in P:
        s = int(t // 1000)
        if c == 37 + s % 3:
            par_seconde.setdefault(s, []).append((t, c, n))
    toutes4 = completes = memes = trames = 0
    for s, liste in par_seconde.items():
        phases = [rng.uniform(0, T) for _ in range(4)]
        retards = [rng.uniform(0, retard_max) for _ in range(4)]
        vues = [{n for t, c, n in liste if t - s * 1000 >= r and entendu(t, c, ph, fenetre, canal_fixe=c)}
                for ph, r in zip(phases, retards)]
        for _, _, n in liste:
            trames += 1
            toutes4 += all(n in v for v in vues)
        if all(vues):
            completes += 1
            memes += bool(set.intersection(*vues))
    ns = len(par_seconde)
    return 100.0 * toutes4 / trames, 100.0 * completes / ns, 100.0 * memes / ns


def main():
    print("Recepteur seul (portatif, nacelle), canal tournant a chaque intervalle de 60 ms")
    print("  reglage                          tag   trames/s   cycles entendus   trous > 1,2 s par minute")
    cas = [("double (versions publiees)", 30.0, None), ("1M seul, fenetre 50 ms", 50.0, None),
           ("1M seul, continu (1.9.0, 1.3.0)", 60.0, None), ("1M seul, canal impose 1 s", 60.0, 1000.0),
           ("1M seul, canal impose 10 s", 60.0, 10000.0)]
    for nom, fen, tourne in cas:
        for tag in (5, 6):
            a, b, c = recepteur_seul(tag, fen, None, tourne)
            print(f"  {nom:33s} fw {tag}   {a:5.2f}      {b:5.1f} %          {c:5.1f}")
    a, b, c = recepteur_seul(0, 60.0, 37)
    print(f"  {'canal unique (tag et recepteur)':33s} —      {a:5.2f}      {b:5.1f} %          {c:5.1f}")

    print("\nToit : 4 voies sur le meme canal pendant 1 s")
    print("  reglage                tag   trames entendues par les 4   secondes ou les 4 mesurent   ... la meme trame")
    for nom, fen, ret in (("double (publiees)", 30.0, 200.0), ("1M seul, sans le top", 60.0, 200.0),
                          ("1M seul, canal au top", 60.0, 0.0)):
        for tag in (5, 6):
            a, b, c = toit(tag, fen, ret)
            print(f"  {nom:22s} fw {tag}        {a:5.1f} %                    {b:5.1f} %                 {c:5.1f} %")
    print("  « canal au top » (toit 1.9.0, voies 2.3.0, protocole 5 du bus) : les voies changent de canal a l'impulsion")
    print("  de synchro ; « sans le top » : au tour suivant de leur boucle principale, comme les voies 2.2.0.")

    print("\nVersions publiees, aucun tag en vue : 10 s d'ecoute double puis 60 s de PHY codee seule, en boucle")
    print("(commun/include/ecoute.h avec ECOUTE_CODEE a 1).")
    print(f"  part du temps passee a ecouter le 1M : {100 * (10 * 0.5) / 70:.0f} % (double : la moitie de 10 s sur 70)")
    print("  un tag sans PHY codee (firmware 6) qui arrive a portee pendant les 60 s n'est pas entendu avant leur fin :")
    print(f"  attente moyenne {(60 * 30 + 10 * 0) / 70:.0f} s, 60 s au pire, avant sa premiere trame")


if __name__ == "__main__":
    main()
