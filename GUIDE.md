# Journal d'activité pour DSi XL / DSi / DS

Le Journal d'activité de la 3DS, sans le compteur de pas. Il est fait de deux morceaux :

- **Journal_activite.nds** : l'application que vous ouvrez pour voir vos temps de jeu.
- **nds-bootstrap modifié** : le programme avec lequel TWiLight Menu++ lance les jeux. Il contient le chronomètre.

La DS et la DSi n'enregistrent aucun temps de jeu elles-mêmes. Sans le deuxième morceau, l'application n'a rien à afficher.

> **À savoir avant d'installer :** le chronomètre marche sur une DSi XL, mais il reste récent. Faites la sauvegarde de l'étape 1 et l'essai de l'étape 4.

## Installer

Il faut déjà avoir TWiLight Menu++ sur la carte SD (ou sur la carte flash).

> **Vous venez de GitHub ?** Le dossier `A_COPIER_SUR_LA_SD` n'est pas dans le dépôt public. Téléchargez le zip de la [dernière version](https://github.com/TW9pdev/ds-activity-log/releases/latest) (sans sons) : son dossier `COPY_TO_SD` le remplace. Pour l'étape 3, renommez-le `A_COPIER_SUR_LA_SD` et placez-le dans le dossier du projet, ou comparez les fichiers vous-même.

Suivez les étapes dans l'ordre :

1. **Copiez toute la carte SD sur le PC**, fichiers cachés compris. Cette copie contient vos sauvegardes de jeux (`.sav`) et vos fichiers d'origine : gardez-la.
2. Copiez le contenu de `A_COPIER_SUR_LA_SD` à la racine de la carte et acceptez de remplacer les fichiers.
3. **Éjectez la carte, rebranchez-la**, puis double-cliquez sur `Verifier_la_carte.bat`, dans le dossier du projet. Il compare les fichiers de la carte avec ceux du PC, sans rien modifier. Il doit afficher « Tout est bon ». Un lecteur de carte défaillant peut abîmer des fichiers sans afficher d'erreur : c'est ce que cette étape détecte. Vos jeux et vos sauvegardes ne sont pas contrôlés.
4. **Essayez d'abord un jeu sans importance** : jouez deux minutes, sauvegardez dans le jeu, quittez, puis vérifiez que la sauvegarde est bien là.
5. Ouvrez `Journal_activite.nds` depuis TWiLight Menu++ : le jeu doit y être.

La version de l'application est écrite en haut de la fenêtre des langues (touche SELECT sur l'accueil). Les versions 7 et 8 sont gardées dans `anciennes_versions` (dossier absent du dépôt public). Revenir à l'une d'elles garde vos temps de jeu ; la version 7 oublie en plus le rangement de la logithèque fait depuis.

Pour retirer complètement le chronomètre, reprenez dans la copie de l'étape 1 `_nds/nds-bootstrap-release.nds`, et `_nds/nds-bootstrap-nightly.nds` s'il y était.

**Sur carte flash**, vérifiez dans les réglages de TWiLight Menu++ que les jeux sont lancés avec nds-bootstrap et non avec le programme de la carte (« kernel »). Sinon, rien n'est compté.

Le nds-bootstrap fourni est la version 2.17.0. Avec un TWiLight Menu++ beaucoup plus ancien ou plus récent, il peut ne pas bien s'accorder : mettez d'abord TWiLight Menu++ à jour, puis copiez ces fichiers.

Vérifiez aussi la date et l'heure de la console : le journal s'en sert.

## Ce qui est compté

| Lancement | Compté ? |
|---|---|
| Jeu DS (.nds) lancé par TWiLight Menu++ avec nds-bootstrap | Oui |
| DSiWare lancé avec nds-bootstrap | Utilisation oui ; durée jusqu'à la dernière ouverture du menu en jeu (L + Bas + Select), donc toujours affichée avec « ≥ » |
| Cartouche d'origine | Non |
| Jeu lancé depuis le menu d'origine de la DSi | Non |
| Jeu lancé par le menu propre à une carte flash | Non |
| Homebrew, émulateurs, jeux GBA | Non |
| Golden Sun : Obscure Aurore sur carte flash | Utilisation oui, durée non |
| Temps joué avant l'installation | Non, il n'existe nulle part |

- La durée est écrite pendant la partie. Une coupure perd au plus une minute environ sur DSi, et environ 15 à 30 secondes en mode carte flash.
- « ≥ » veut dire « au moins » : une partie n'a pas été mesurée en entier (DSiWare, ou mesure abîmée puis refusée). « ? » veut dire « durée inconnue ». Rien n'est estimé, et le temps moyen ne compte que les parties mesurées en entier.
- Les minutes entamées ne sont pas affichées : 0:05 + 0:03 + 0:02 peut donner un total de 0:11. Le total est juste, il compte aussi les secondes cachées de chaque jeu.
- Au-delà de 1 024 jeux différents, les suivants sont comptés, mais sans nom ni icône.
- Si la carte SD est pleine, les dernières parties sont gardées à part, dans une place déjà réservée (une dizaine de parties courantes). L'application vous prévient.

## Commandes

| Écran | Boutons (tout marche aussi au stylet) |
|---|---|
| Accueil | Haut/Bas et A ; SELECT ou le petit bouton en bas à droite : langue ; START pour quitter |
| Statistiques | Gauche/Droite : date ; L/R : jour, semaine, mois, année ; Y : temps ou utilisations ; X : liste ou graphique ; START : aujourd'hui ; B : retour |
| Ma logithèque | Croix : choisir ; L/R : pages ; X : classement ; Y : retirer ; B : retour. Au stylet, gardez une icône appuyée un court instant, puis faites-la glisser |
| Classement | Haut/Bas : choisir ; X : ordre suivant ; B : retour |

## Langue

L'application choisit sa langue dans cet ordre :

```
votre choix dans l'application → langue de TWiLight Menu++ → langue de la console → anglais
```

14 langues : français, anglais, allemand, italien, espagnol, japonais, chinois simplifié, coréen, polonais, portugais, russe, suédois, turc, néerlandais. Les noms des jeux suivent la langue de la console ; un nom que l'application ne sait pas écrire est remplacé par le nom anglais. Le choix est gardé dans `_nds/journal_langue.txt` (« Automatique » efface ce fichier). Les textes sont dans `outils/langues.py` ; les traductions n'ont pas été relues par des personnes dont c'est la langue.

## Mettre à jour sans retirer la carte SD

Le homebrew **ftpd** existe pour DS (`ftpd.nds`). Lancez-le depuis TWiLight Menu++, connectez-vous à l'adresse affichée depuis le PC ou le Raspberry Pi, puis remplacez les fichiers. En mode DSi, le Wi-Fi WPA2 est accepté ; en mode DS, seulement un réseau ouvert ou WEP. Je n'ai pas testé ftpd avec ce projet.

**Une mise à jour de TWiLight Menu++ peut remplacer le nds-bootstrap modifié.** L'application vous prévient alors à l'ouverture (« Le chronomètre n'est pas installé »). Recopiez le dossier `_nds`. Vos temps déjà enregistrés restent dans `_nds/journal`.

## Vos données

Pour sauvegarder votre journal, copiez sur le PC :

- le dossier `_nds/journal` ;
- le fichier `_nds/nds-bootstrap/softResetParams.bin`, qui contient **la dernière partie jouée** (elle rejoint le dossier au lancement de jeu suivant).

Pour le restaurer, remettez les deux au même endroit. Rien n'est envoyé sur Internet.

**Copie de secours :** à chaque ouverture, l'application compare le journal et sa copie, `_nds/journal/sessions.bak`, partie par partie.

- Une partie manque dans la copie : elle est ajoutée toute seule.
- Une partie manque dans le journal (fichier abîmé ou effacé) : l'application propose de la **remettre**.
- Vous avez effacé le journal exprès : répondez **Non**, puis **Oui** à « Ne plus demander ? ». L'ancienne copie n'est pas effacée, elle devient `sessions.o01`. Pour la reprendre, renommez-la `sessions.bak`.

**Parties mal datées :** si un jeu a été lancé avec une horloge déréglée, sa date est impossible (dans le futur, ou avant décembre 2026, quand le chronomètre n'existait pas). L'application propose de l'ignorer. Le temps reste dans les totaux, mais plus dans les Statistiques, et le journal n'est pas modifié. Pour changer d'avis, effacez `_nds/journal/dates.txt` : la question reviendra. Si c'est la date actuelle de la console qui est fausse, l'application demande seulement de la régler.

**Rangement de la logithèque :** il a aussi sa copie de secours, `_nds/journal/ordre.dat.bak`.

La copie est sur la même carte : elle ne remplace pas une sauvegarde sur le PC. Un morceau abîmé avant la toute première copie ne peut pas être retrouvé.

## Fenêtre des logiciels ajoutés

Quand vous entrez dans Ma logithèque, une fenêtre montre les jeux ajoutés depuis la dernière fois, huit par page. **Suivant** (ou A) passe à la page suivante, **Fermer** ou **OK** (ou B) la ferme. Elle ne revient que pour d'autres nouveaux jeux. La première fois, tous vos jeux y apparaissent.

## Ce qui a été testé

- **Sur une vraie DSi XL :** la version 9, installée le 31/12/2026 (« tout marche » d'après son utilisateur). La mesure d'un jeu a été essayée avec la version 8, dont le chronomètre est identique.
- **Dans l'émulateur melonDS et sur PC :** la version 9, avec des milliers de cartes simulées et de vrais jeux.
- **Pas testé :** les DSiWare, une vraie carte flash et une longue utilisation sur console.

Le détail et l'historique des essais sont dans [ESSAIS.md](ESSAIS.md).

## Recompiler et licences

- Application : `application/`, `commun/`, script `outils/compiler_application.sh`.
- nds-bootstrap : version 2.17.0 de github.com/DS-Homebrew/nds-bootstrap, modifiée par `outils/patch_nds_bootstrap.py`. Les changements sont lisibles dans `nds-bootstrap-journal/journal.patch`. Script : `outils/compiler_nds_bootstrap.sh`.
- Outils : devkitARM r65, libnds 1.8.3, libfat 1.1.5.
- nds-bootstrap et ce projet : GPL-3.0 (`nds-bootstrap-journal/LICENSE`). Police M PLUS 1p : licence OFL (`application/polices/OFL.txt`). Chinois et coréen : polices Noto Sans SC et KR, licence OFL (`outils/polices_asie/`).
- Les écrans ont été redessinés ; aucun graphisme de Nintendo n'est inclus. Le dépôt public n'a aucun son (voir ci-dessous). Projet non affilié à Nintendo.

**Sons :** sans fichier de son, l'application se compile et marche en silence. Les fichiers du dossier `sons`, absent du dépôt public, sont ceux de l'application 3DS et appartiennent à Nintendo. Ils sont intégrés pour un usage personnel : ne publiez ni ce dossier, ni `application/data/*.adp`, ni `journal_musiques.bin`, ni l'application compilée avec. Pour les reconvertir : `python outils/convertir_sons.py <ffmpeg.exe>`.

**Musiques :** l'application les lit dans `_nds/journal_musiques.bin`. Si ce fichier manque, elle marche sans musique.
