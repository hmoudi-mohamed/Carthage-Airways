#ifndef VOL_H
#define VOL_H

/* BACKEND : aucune ligne GTK ici. Les vols sont enregistrés dans vols.txt. */

#define VOL_FICHIER "vols.txt"
#define VOL_MAX 500

typedef struct {
    char id[20];
    int  passagers;
    char ville_dep[40], ville_arr[40];
    char iata_dep[8],   iata_arr[8];
    char date[12];              /* JJ/MM/AAAA */
    char avion[20];             /* vide = pas encore affecté */
    char h_dep[8], h_arr[8];    /* HH:MM */
    int  annule;                /* 0 = programmé, 1 = annulé */
} Vol;

typedef struct {
    char id[20], ville_dep[40], ville_arr[40], date[12];
    int  statut;    /* 0 tous, 1 programmés, 2 annulés */
    int  periode;   /* 0 journée, 1 matin, 2 après-midi, 3 soir */
} Filtre;

int  vol_charger(Vol t[], int max);              /* retourne le nombre de vols */
int  vol_index(const Vol t[], int n, const char *id);
int  vol_duree(const char *h_dep, const char *h_arr);   /* minutes, -1 si erreur */

/* Les fonctions suivantes retournent NULL si tout va bien,
   sinon le message d'erreur à afficher. */
const char *vol_ajouter(const Vol *v);
const char *vol_modifier(const Vol *v);
const char *vol_supprimer(const char *id);
const char *vol_annuler(const char *id);
const char *vol_affecter(const char *id, const char *avion);

int  vol_correspond(const Vol *v, const Filtre *f);
void vol_trier(Vol t[], int n, int critere);     /* 0 date, 1 id, 2 passagers, 3 durée */

#endif
