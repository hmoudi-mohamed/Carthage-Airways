#include <stdio.h>
#include <string.h>
#include "vol.h"

/* ------------------------------------------------------------ */
/* Calcul de la duree et controle de saisie                      */
/* ------------------------------------------------------------ */

int calculer_duree(Heure dep, Heure arr)
{
    return (arr.h * 60 + arr.m) - (dep.h * 60 + dep.m);
}

int controle_saisie(Vol v)
{
    if (v.id <= 0)                                   return 0;
    if (strlen(v.depart) == 0 || strlen(v.destination) == 0) return 0;
    if (strcmp(v.depart, v.destination) == 0)        return 0;  /* villes differentes */
    if (v.date.jour < 1 || v.date.jour > 31)         return 0;
    if (v.date.mois < 1 || v.date.mois > 12)         return 0;
    if (v.date.annee < 2026)                         return 0;
    if (v.hDep.h < 0 || v.hDep.h > 23 || v.hDep.m < 0 || v.hDep.m > 59) return 0;
    if (v.hArr.h < 0 || v.hArr.h > 23 || v.hArr.m < 0 || v.hArr.m > 59) return 0;
    if (calculer_duree(v.hDep, v.hArr) <= 0)         return 0;  /* arrivee apres depart */
    if (v.nbPassagers < 0)                           return 0;
    return 1;
}

/* ------------------------------------------------------------ */
/* Lecture / ecriture d'une ligne du fichier                     */
/* ------------------------------------------------------------ */

static int lire_vol(FILE *f, Vol *v)
{
    return fscanf(f, "%d %s %s %d %d %d %d %d %d %d %d %s %d",
                  &v->id, v->depart, v->destination,
                  &v->date.jour, &v->date.mois, &v->date.annee,
                  &v->hDep.h, &v->hDep.m, &v->hArr.h, &v->hArr.m,
                  &v->duree, v->avion, &v->nbPassagers) == 13;
}

static void ecrire_vol(FILE *f, Vol v)
{
    fprintf(f, "%d %s %s %d %d %d %d %d %d %d %d %s %d\n",
            v.id, v.depart, v.destination,
            v.date.jour, v.date.mois, v.date.annee,
            v.hDep.h, v.hDep.m, v.hArr.h, v.hArr.m,
            v.duree, v.avion, v.nbPassagers);
}

/* ------------------------------------------------------------ */
/* CRUD                                                          */
/* ------------------------------------------------------------ */

Vol chercher_vol(char *fichier, int id)
{
    Vol v, introuvable;
    FILE *f = fopen(fichier, "r");

    introuvable.id = -1;
    if (f == NULL) return introuvable;

    while (lire_vol(f, &v)) {
        if (v.id == id) {
            fclose(f);
            return v;
        }
    }
    fclose(f);
    return introuvable;
}

int ajouter_vol(char *fichier, Vol v)
{
    FILE *f;

    if (!controle_saisie(v))              return -1;
    if (chercher_vol(fichier, v.id).id != -1) return 0;   /* unicite */

    v.duree = calculer_duree(v.hDep, v.hArr);
    if (strlen(v.avion) == 0) strcpy(v.avion, "NONE");

    f = fopen(fichier, "a");
    if (f == NULL) return 0;
    ecrire_vol(f, v);
    fclose(f);
    return 1;
}

int modifier_vol(char *fichier, int id, Vol nouv)
{
    Vol v;
    FILE *f, *tmp;
    int trouve = 0;

    nouv.id = id;
    if (!controle_saisie(nouv)) return -1;

    f = fopen(fichier, "r");
    tmp = fopen("tmp.txt", "w");
    if (f == NULL || tmp == NULL) return 0;

    while (lire_vol(f, &v)) {
        if (v.id == id) {
            nouv.duree = calculer_duree(nouv.hDep, nouv.hArr);
            if (strlen(nouv.avion) == 0) strcpy(nouv.avion, v.avion);
            ecrire_vol(tmp, nouv);
            trouve = 1;
        } else {
            ecrire_vol(tmp, v);
        }
    }
    fclose(f);
    fclose(tmp);
    remove(fichier);
    rename("tmp.txt", fichier);
    return trouve;
}

int supprimer_vol(char *fichier, int id)
{
    Vol v;
    FILE *f, *tmp;
    int trouve = 0;

    f = fopen(fichier, "r");
    tmp = fopen("tmp.txt", "w");
    if (f == NULL || tmp == NULL) return 0;

    while (lire_vol(f, &v)) {
        if (v.id == id) trouve = 1;
        else            ecrire_vol(tmp, v);
    }
    fclose(f);
    fclose(tmp);
    remove(fichier);
    rename("tmp.txt", fichier);
    return trouve;
}

/* ------------------------------------------------------------ */
/* Recherche multicriteres                                       */
/* ------------------------------------------------------------ */

int filtrer_vols(char *fichier, char *depart, char *destination, Vol tab[], int max)
{
    Vol v;
    int n = 0;
    FILE *f = fopen(fichier, "r");

    if (f == NULL) return 0;
    while (n < max && lire_vol(f, &v)) {
        if (strlen(depart) > 0 && strcmp(v.depart, depart) != 0)             continue;
        if (strlen(destination) > 0 && strcmp(v.destination, destination) != 0) continue;
        tab[n++] = v;
    }
    fclose(f);
    return n;
}

/* ------------------------------------------------------------ */
/* Affectation d'un avion (capacite fournie par le module avions) */
/* ------------------------------------------------------------ */

int affecter_avion(char *fichier, int idVol, char *avion, int capacite)
{
    Vol v = chercher_vol(fichier, idVol);

    if (v.id == -1) return 0;                       /* vol introuvable */
    if (capacite < v.nbPassagers) return -1;        /* capacite insuffisante */

    strcpy(v.avion, avion);
    return modifier_vol(fichier, idVol, v);
}

/* ------------------------------------------------------------ */
/* Affichage console                                             */
/* ------------------------------------------------------------ */

void afficher_vols(char *fichier)
{
    Vol v;
    FILE *f = fopen(fichier, "r");

    if (f == NULL) { printf("Aucun vol.\n"); return; }
    while (lire_vol(f, &v))
        printf("Vol %d : %s -> %s | %02d/%02d/%04d | %02d:%02d-%02d:%02d (%dh%02d) | avion %s | %d passagers\n",
               v.id, v.depart, v.destination,
               v.date.jour, v.date.mois, v.date.annee,
               v.hDep.h, v.hDep.m, v.hArr.h, v.hArr.m,
               v.duree / 60, v.duree % 60, v.avion, v.nbPassagers);
    fclose(f);
}

/* ------------------------------------------------------------ */
/* Petit test : make test  (compile avec -DTEST_VOL)             */
/* ------------------------------------------------------------ */
#ifdef TEST_VOL
int main(void)
{
    Vol v, res[50];
    int n;

    remove("vols.txt");

    v.id = 101;
    strcpy(v.depart, "Tunis"); strcpy(v.destination, "Paris");
    v.date.jour = 25; v.date.mois = 12; v.date.annee = 2026;
    v.hDep.h = 8;  v.hDep.m = 30;
    v.hArr.h = 11; v.hArr.m = 5;
    strcpy(v.avion, "");
    v.nbPassagers = 150;

    printf("Ajout 101        : %d (1 = ok)\n", ajouter_vol("vols.txt", v));
    printf("Ajout doublon    : %d (0 = existe deja)\n", ajouter_vol("vols.txt", v));

    v.id = 102; v.hArr.h = 7;
    printf("Horaire invalide : %d (-1 = invalide)\n", ajouter_vol("vols.txt", v));

    v.id = 103; strcpy(v.destination, "Rome"); v.hDep.h = 6; v.hArr.h = 7; v.hArr.m = 30;
    printf("Ajout 103        : %d\n", ajouter_vol("vols.txt", v));

    printf("Avion trop petit : %d (-1)\n", affecter_avion("vols.txt", 101, "AV01", 100));
    printf("Avion ok         : %d (1)\n", affecter_avion("vols.txt", 101, "AV02", 180));

    n = filtrer_vols("vols.txt", "Tunis", "", res, 50);
    printf("Vols depuis Tunis: %d\n", n);

    v = chercher_vol("vols.txt", 103);
    v.nbPassagers = 90;
    printf("Modif 103        : %d\n", modifier_vol("vols.txt", 103, v));
    printf("Suppr 101        : %d\n", supprimer_vol("vols.txt", 101));
    printf("Suppr inconnu    : %d (0)\n\n", supprimer_vol("vols.txt", 999));

    afficher_vols("vols.txt");
    return 0;
}
#endif
