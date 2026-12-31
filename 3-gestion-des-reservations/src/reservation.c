#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "reservation.h"
const char *CLASSES[] = {"Économique", "Affaires", "Première"};
const char *STATUTS[] = {"Confirmée", "En attente", "Annulée"};

int lire_res(FILE *f, Reservation *r)
{
    return fscanf(f, "%19s %19s %19s %d %d %d %d %d %d %d %d %d %d %f",
        r->id, r->passager, r->vol, &r->date.j, &r->date.m, &r->date.a, &r->classe,
        &r->rang, &r->lettre, &r->statut, &r->repas, &r->pmr, &r->bagages, &r->prix) == 14;
}
static void ecrire_res(FILE *f, Reservation r)
{
    fprintf(f, "%s %s %s %d %d %d %d %d %d %d %d %d %d %.2f\n", r.id, r.passager, r.vol,
        r.date.j, r.date.m, r.date.a, r.classe, r.rang, r.lettre, r.statut,
        r.repas, r.pmr, r.bagages, r.prix);
}
/* prix.txt : "id prix" (le module vols n'a pas de prix) */
static float prix_vol(const char *id)
{
    char v[20];
    float p, r = 0;
    FILE *f = fopen("prix.txt", "r");
    if (!f) return 0;
    while (!r && fscanf(f, "%19s %f", v, &p) == 2)
        if (!strcmp(v, id)) r = p;
    fclose(f);
    return r;
}
/* format du module vols :
   id;passagers;dep;arr;iata;iata;JJ/MM/AAAA;avion;HH:MM;HH:MM;annule */
int lire_vol(FILE *f, Vol *v)
{
    char l[512], *c[11], *p;
    int n;
    while (fgets(l, sizeof l, f)) {
        l[strcspn(l, "\r\n")] = '\0';
        for (n = 0, p = l; p && n < 11; n++) {
            c[n] = p;
            if ((p = strchr(p, ';'))) *p++ = '\0';
        }
        if (n < 11 || sscanf(c[6], "%d/%d/%d", &v->d.j, &v->d.m, &v->d.a) != 3
            || sscanf(c[8], "%d:%d", &v->d.h, &v->d.mn) != 2) continue;
        v->ar = v->d;
        if (sscanf(c[9], "%d:%d", &v->ar.h, &v->ar.mn) != 2) continue;
        if (v->ar.h * 60 + v->ar.mn <= v->d.h * 60 + v->d.mn) {   /* lendemain */
            struct tm t = {0};
            t.tm_mday = v->d.j + 1; t.tm_mon = v->d.m - 1; t.tm_year = v->d.a - 1900;
            t.tm_hour = 12;
            mktime(&t);
            v->ar.j = t.tm_mday; v->ar.m = t.tm_mon + 1; v->ar.a = t.tm_year + 1900;
        }
        snprintf(v->id, sizeof v->id, "%s", c[0]);
        snprintf(v->dep, sizeof v->dep, "%s", c[2]);
        snprintf(v->dest, sizeof v->dest, "%s", c[3]);
        v->places = atoi(c[1]);
        v->annule = atoi(c[10]);
        v->prix = prix_vol(v->id);
        return 1;
    }
    return 0;
}
int chercher_res(const char *id, Reservation *r)
{
    FILE *f = fopen(F_RES, "r");
    int ok = 0;
    if (!f) return 0;
    while (!ok && lire_res(f, r)) ok = !strcmp(r->id, id);
    fclose(f);
    return ok;
}
int chercher_vol(const char *id, Vol *v)
{
    FILE *f = fopen(F_VOL, "r");
    int ok = 0;
    if (!f) return 0;
    while (!ok && lire_vol(f, v)) ok = !strcmp(v->id, id);
    fclose(f);
    return ok;
}
int ajouter_res(Reservation r)
{
    Reservation x;
    FILE *f;
    if (chercher_res(r.id, &x) || !(f = fopen(F_RES, "a"))) return 0;
    ecrire_res(f, r);
    fclose(f);
    return 1;
}
/* n == NULL : suppression, sinon remplacement */
static int reecrire(const char *id, Reservation *n)
{
    Reservation r;
    int ok = 0;
    FILE *f = fopen(F_RES, "r"), *t;
    if (!f) return 0;
    if (!(t = fopen("tmp.txt", "w"))) { fclose(f); return 0; }
    while (lire_res(f, &r)) {
        if (strcmp(r.id, id)) ecrire_res(t, r);
        else { ok = 1; if (n) ecrire_res(t, *n); }
    }
    fclose(f); fclose(t);
    rename("tmp.txt", F_RES);
    return ok;
}
int modifier_res(Reservation r) { return reecrire(r.id, &r); }
int supprimer_res(const char *id) { return reecrire(id, NULL); }

int siege_occupe(Reservation r)
{
    Reservation x;
    int oc = 0;
    FILE *f = fopen(F_RES, "r");
    if (!f) return 0;
    while (!oc && lire_res(f, &x))
        oc = strcmp(x.id, r.id) && !strcmp(x.vol, r.vol) && x.statut != 2
             && x.rang == r.rang && x.lettre == r.lettre;
    fclose(f);
    return oc;
}
int places_libres(const char *vol)
{
    Vol v;
    Reservation r;
    FILE *f;
    if (!chercher_vol(vol, &v)) return 0;
    if ((f = fopen(F_RES, "r"))) {
        while (lire_res(f, &r))
            if (!strcmp(r.vol, vol) && r.statut != 2) v.places--;
        fclose(f);
    }
    return v.places;
}
static time_t temps(Date d)
{
    struct tm t = {0};
    t.tm_mday = d.j; t.tm_mon = d.m - 1; t.tm_year = d.a - 1900;
    t.tm_hour = d.h; t.tm_min = d.mn; t.tm_isdst = -1;
    return mktime(&t);
}
int conflit_horaire(Reservation r, char *autre)
{
    Vol a, b;
    Reservation x;
    int c = 0;
    FILE *f;
    if (!chercher_vol(r.vol, &a) || !(f = fopen(F_RES, "r"))) return 0;
    while (!c && lire_res(f, &x)) {
        if (!strcmp(x.id, r.id) || strcmp(x.passager, r.passager) || x.statut == 2) continue;
        if (chercher_vol(x.vol, &b) && temps(a.d) < temps(b.ar) && temps(b.d) < temps(a.ar)) {
            c = 1;
            strcpy(autre, x.vol);
        }
    }
    fclose(f);
    return c;
}
float calculer_prix(Reservation r)
{
    const float coef[] = {1.0, 1.8, 2.5};
    Vol v;
    if (!chercher_vol(r.vol, &v)) return 0;
    return v.prix * coef[r.classe] + 20 * r.repas + 15 * r.pmr + 40 * r.bagages;   
}
float remboursement(Reservation r)
{
    Vol v;
    double h;
    if (!chercher_vol(r.vol, &v)) return 0;
    h = difftime(temps(v.d), time(NULL)) / 3600;
    return v.annule || h > 48 ? r.prix : h >= 24 ? r.prix / 2 : 0;
}
