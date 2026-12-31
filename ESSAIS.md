# Historique des essais

Du plus ancien au plus récent. Pour l'état actuel, voir le [guide](GUIDE.md).

## Versions 1 à 7

Dans melonDS, en mode carte flash :

- Mario Kart DS chronométré pendant plus de 3 minutes, sans temps perdu en route ;
- la sauvegarde du jeu : créée, puis retrouvée intacte au lancement suivant, pendant que le chronomètre écrivait ;
- quitter le jeu, redémarrer le jeu, premier lancement sur une carte neuve ;
- l'application avec un journal vide, un journal abîmé et un journal de 512 jeux et 12 000 parties.

Audit de robustesse (30/12/2026), refaisable avec `outils/tests/` :

- l'application a lu 6 700 cartes SD fabriquées, dont beaucoup abîmées exprès, avec des appuis au hasard et des horloges extrêmes, sous un détecteur d'erreurs mémoire : aucune anomalie ;
- le chronomètre a fait 20 000 lancements au hasard avec des fichiers abîmés, et 111 coupures simulées : aucun jeu perdu ;
- dans l'émulateur, avec les vrais fichiers de la console, l'application est restée utilisable sur 8 cartes (normale, vide, 200 000 parties, 5 abîmées).

Corrections après une relecture extérieure (31/12/2026) : carte pleine, mesures abîmées, durées incomplètes, copie de secours, accueil, stylet :

- 2 800 nouvelles cartes simulées, sans anomalie ; carte pleine simulée jusqu'à 39 parties de suite, avec coupures : chaque partie est gardée ou annoncée comme perdue ;
- dans l'émulateur, Mario Kart DS lancé sur une carte vraiment pleine : la partie précédente a été mise de côté, puis rangée une fois la place revenue ;
- à cette date, pas encore essayé sur la vraie console (fait depuis, avec la version 7).

Corrections après l'audit (31/12/2026) : mesure abîmée, journal ou copie abîmés, journal effacé, parties datées du futur, version « nightly », icône abîmée :

- `outils/tests/journal.cpp` abîme le journal, puis la copie, puis les deux : toutes les parties reviennent ;
- 1 500 mesures abîmées : aucune heure inventée ; huit erreurs remises exprès dans le code ont toutes été détectées ;
- dans l'émulateur : les nouveaux messages, et Mario Kart DS avec une carte pleine puis libérée ;
- à cette date, pas encore essayé sur la vraie console (fait depuis, avec la version 7).

Sur une vraie DSi XL (30/12/2026) : premier essai réussi, avec le nombre de jeux et d'utilisations corrects. La date de dernière utilisation et les temps par jour étaient faux (année lue sur deux chiffres) ; c'est corrigé et vérifié dans l'émulateur.

Fluidité des Statistiques (31/12/2026) : chaque période est dessinée une fois, gardée en mémoire vidéo, puis déplacée. `ECRAN=1` devant `lancer.sh` vérifie en plus que l'écran ainsi composé est identique, point par point, à un écran entièrement redessiné. En mode « Temps de jeu », la bulle montre le logiciel le plus utilisé de la période, comme sur la 3DS ; les totaux restent dans la liste (X).

Langues (31/12/2026) : `outils/tests/planche.py` dessine tous les écrans et tous les messages dans les 14 langues et signale les textes coupés : aucun. 1 800 cartes simulées avec des langues et des réglages au hasard, sans anomalie. Dans l'émulateur : détection, choix manuel et choix gardé après un redémarrage.

Version avec les langues, la fluidité et la nouvelle bulle : installée le 31/12/2026 sur une vraie DSi XL, « tout marche » d'après son utilisateur.

« Reset Game » (menu en jeu) fige parfois le jeu dans l'émulateur : 1 fois sur 12 avec ma version, 1 fois sur 10 avec le nds-bootstrap d'origine. Le défaut existait donc déjà.

## Version 8 (31/12/2026)

Quinze corrections après une critique et un audit : dates impossibles, durées après minuit, messages l'un après l'autre, rangement protégé, journal coupé, plus de 512 jeux, axe du graphique, prénoms, guide.

- `outils/tests/journal.cpp` (avec un argument) : 40 coupures du journal, 300 rangements abîmés, dates impossibles, ancien rangement relu. 37 échecs avec la version 7, aucun avec la version 8.
- `outils/tests/messages.sh` : enchaînement des messages, prénoms, carte bloquée. Trois erreurs remises exprès sont détectées.
- 2 700 cartes simulées, sans anomalie ; aucun texte coupé dans les 14 langues.
- Dans l'émulateur : une copie des vraies données (mêmes totaux, rangement relu), deux parties mal datées, et Mario Kart DS avec un journal coupé puis une carte pleine. La sauvegarde du jeu est restée présente.
- Sur la vraie DSi XL, par son utilisateur : le journal s'ouvre, et un jeu de quelques minutes est bien mesuré. Une partie d'environ 30 secondes coupée avec POWER s'affiche 0:00 : c'est normal, moins d'une minute. La relecture de la carte montre que la partie est comptée, mais que ses secondes n'ont pas été enregistrées : c'est la limite d'une minute écrite dans le guide.

## Version 9 (31/12/2026)

Vue par mois rapprochée d'une photo de vraie 3DS : bouton « Ce mois », repères 10, 20 et dernier jour, « 0 h » en bas de l'échelle, « Temps de jeu » à droite. En « Nbre d'utilisations », la photo montre le logiciel le plus lancé (choix du projet : la 3DS affiche des pas à cet endroit).

- 800 cartes simulées sans anomalie ; aucun texte coupé dans les 14 langues.
- Dans l'émulateur, avec une copie des vraies données : boutons, dates et photo corrects, journal intact, fluidité inchangée.
- Le chronomètre est celui de la version 8.
- Sur la vraie DSi XL : « tout marche » d'après son utilisateur.
