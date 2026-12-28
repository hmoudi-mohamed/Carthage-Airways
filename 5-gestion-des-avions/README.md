# 5. Gestion des avions

Interface GTK 2 / Glade-2 : page d'accueil, menu administrateur, gestion des avions
(liste, statistiques, disponibilité, maintenance, historique) et consultation
des avions par le personnel navigant.

## Compilation
1. Créer un projet Glade-2 et y placer `project1.glade`, puis « Construire ».
2. Copier `pixmaps/` et `src/` dans le projet (après « Construire »).
3. Dans `src/Makefile.am`, ajouter aux sources :
   `avion.c avion.h vol.c vol.h calcul.c calcul.h intervention.c intervention.h`
4. Copier les fichiers `.txt` à la racine du projet.
5. `./autogen.sh && make`, puis lancer le programme depuis la racine du projet.

## Fichiers de données
`vols.txt`, `reservations.txt`, `users.txt` : données de test uniquement.

## Crédits photos (Wikimedia Commons, recadrées et fusionnées)
M. Schwartz (CC BY 3.0), B. Nyman (CC BY 2.0).
