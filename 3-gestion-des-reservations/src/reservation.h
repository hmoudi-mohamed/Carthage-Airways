#ifndef RESERVATION_H
#define RESERVATION_H
#include <stdio.h>
#define F_RES "reservations.txt"
#define F_VOL "vols.txt"

typedef struct { int j, m, a, h, mn; } Date;
typedef struct { char id[20], dep[40], dest[40]; Date d, ar; float prix; int places, annule; } Vol;
typedef struct {
    char id[20], passager[20], vol[20];
    Date date;                               /* date de reservation */
    int classe, rang, lettre, statut;        /* classe 0..2, statut 0..2 */
    int repas, pmr, bagages;
    float prix;
} Reservation;

extern const char *CLASSES[], *STATUTS[];
int lire_res(FILE *f, Reservation *r);
int lire_vol(FILE *f, Vol *v);
int chercher_res(const char *id, Reservation *r);
int chercher_vol(const char *id, Vol *v);
int ajouter_res(Reservation r);
int modifier_res(Reservation r);
int supprimer_res(const char *id);
int siege_occupe(Reservation r);
int conflit_horaire(Reservation r, char *autre);
int places_libres(const char *vol);
float calculer_prix(Reservation r);
float remboursement(Reservation r);
#endif
