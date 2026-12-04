# Chrono à l'appât par la caméra (sans tag)

Onglet Chrono → « Chrono par la caméra ». Le téléphone, posé à plat à 15-20 cm au-dessus de l'appât, reconnaît les
frelons marqués d'un point de peinture sur le thorax et tient seul le chrono de chacun : distance du nid par le temps
d'aller-retour, comme pour un tag (`appli/src/calc/appat.ts`), pour quatre frelons à la fois (blanc, jaune, bleu,
rose : une couleur par frelon). Les tags ne servent plus qu'à finir.

## Comment ça marche (`appli/src/calc/marques.ts`, `appli/src/app/chrono-camera.tsx`)

- Une photo par seconde environ, réduite à 320 points de large (`expo-image-manipulator`), lue point par point.
- Point de peinture = petite tache de la bonne couleur (8 à 500 points), entourée de sombre (le thorax), à un endroit
  qui a changé par rapport au fond (appât vide, appris au fil des images, figé sous un frelon vu). Un reflet fixe, un
  frelon sans marque ou une tache de couleur sans corps sombre autour ne comptent pas.
- « À l'appât » après 2 images en 4 s ; « parti » après 8 s sans le voir (heure du départ : dernière image où il a
  été vu). Chaque couleur est un faux tag (901 à 904) : chrono, carte et fusion marchent comme pour un tag.
- L'appât est situé par le GPS du téléphone.

## Limites

- **Jamais essayé sur de vrais frelons** : les seuils de couleur viennent d'images fabriquées. « Partager une image »
  envoie l'image telle que l'appli la voit, pour les régler (`REGLAGES_MARQUES`).
- Bleu et rose sont les plus sûrs. Le blanc craint les reflets qui bougent, le jaune ressemble à l'orangé du frelon.
- Cadre serré (une soucoupe), à l'ombre ou sous un éclairage régulier ; le point de peinture doit rester visible
  d'en haut.
- Deux frelons de la même couleur ne se distinguent pas.
- Le téléphone prend une vraie photo à chaque image : batterie et chauffe à surveiller ; certains téléphones gardent
  le bruit de l'obturateur.
- Le temps passé au nid reste le réglage fixe (55 s) : pas de tag, donc pas de mesure du séjour.
