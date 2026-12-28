#ifndef VOL_H
#define VOL_H

/* ===== Gestion des vols - Carthage Airways ===== */

typedef struct { int jour, mois, annee; } Date;
typedef struct { int h, m; } Heure;

typedef struct {
    int   id;              /* identifiant unique                  */
    char  depart[30];      /* ville de depart (sans espace)       */
    char  destination[30]; /* ville de destination (sans espace)  */
    Date  date;
    Heure hDep;            /* heure de depart                     */
    Heure hArr;            /* heure d'arrivee                     */
    int   duree;           /* en minutes (calculee automatiquement) */
    char  avion[20];       /* "NONE" si aucun avion affecte       */
    int   nbPassagers;     /* nombre de passagers prevus          */
} Vol;

/* Calcul et controle */
int calculer_duree(Heure dep, Heure arr);   /* duree en minutes          */
int controle_saisie(Vol v);                 /* 1 = valide, 0 = invalide  */

/* CRUD (administrateur) */
int ajouter_vol(char *fichier, Vol v);           /* 1 ok, 0 id existe deja, -1 saisie invalide */
int modifier_vol(char *fichier, int id, Vol nouv); /* 1 ok, 0 introuvable, -1 saisie invalide    */
int supprimer_vol(char *fichier, int id);        /* 1 ok, 0 introuvable                        */
Vol chercher_vol(char *fichier, int id);         /* retourne un vol avec id = -1 si introuvable */

/* Recherche : depart / destination vides ("") = ignores.
   Remplit tab[] et retourne le nombre de vols trouves. */
int filtrer_vols(char *fichier, char *depart, char *destination, Vol tab[], int max);

/* Affectation d'un avion : 1 ok, 0 vol introuvable, -1 capacite insuffisante */
int affecter_avion(char *fichier, int idVol, char *avion, int capacite);

/* Affichage console (pour tester) */
void afficher_vols(char *fichier);

#endif
