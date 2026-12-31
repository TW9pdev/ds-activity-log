// Journal d'activité DS - musiques de fond lues sur la carte. GPL-3.0-or-later.
#pragma once
enum { SANS_MUSIQUE = -1, MUS_PRINCIPALE, MUS_LOGITHEQUE };
void musOuvrir();             // à appeler une fois la carte prête ; sans fichier, l'application reste muette
void musJouer(int piste);     // fondu, puis changement de piste
void musMaj(bool muet, int charge = 0);   // charge : 1 écran en mouvement, 2 gros dessin ; la lecture attend s'il reste assez de réserve       // à appeler à chaque image
