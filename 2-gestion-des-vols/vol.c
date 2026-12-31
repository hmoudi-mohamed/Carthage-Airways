#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vol.h"

/* ---------- outils de validation ---------- */

static int minutes(const char *s)
{
    int h, m;
    if (strlen(s) != 5 || s[2] != ':' || !isdigit((unsigned char)s[0]) ||
        !isdigit((unsigned char)s[1]) || !isdigit((unsigned char)s[3]) ||
        !isdigit((unsigned char)s[4]))
        return -1;
    h = atoi(s);
    m = atoi(s + 3);
    return (h < 24 && m < 60) ? h * 60 + m : -1;
}

/* Numéro du jour (pour comparer deux dates), -1 si la date est invalide. */
static long jour(const char *s)
{
    int i, j, m, a, k;
    long total;
    int nb[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (strlen(s) != 10 || s[2] != '/' || s[5] != '/')
        return -1;
    for (i = 0; i < 10; i++)
        if (i != 2 && i != 5 && !isdigit((unsigned char)s[i]))
            return -1;
    j = atoi(s);
    m = atoi(s + 3);
    a = atoi(s + 6);
    if (a < 2000 || m < 1 || m > 12)
        return -1;
    if ((a % 4 == 0 && a % 100 != 0) || a % 400 == 0)
        nb[1] = 29;
    if (j < 1 || j > nb[m - 1])
        return -1;

    k = a - 1;
    total = 365L * k + k / 4 - k / 100 + k / 400;
    for (i = 0; i < m - 1; i++)
        total += nb[i];
    return total + j;
}

static int iata_valide(const char *s)
{
    return strlen(s) == 3 && isupper((unsigned char)s[0]) &&
           isupper((unsigned char)s[1]) && isupper((unsigned char)s[2]);
}

int vol_duree(const char *h_dep, const char *h_arr)
{
    int d = minutes(h_dep), a = minutes(h_arr);
    if (d < 0 || a < 0)
        return -1;
    return (a - d + 1440) % 1440;      /* arrivée le lendemain acceptée */
}

static const char *valider(const Vol *v)
{
    const char *champs[] = {v->id, v->ville_dep, v->ville_arr, v->avion};
    int i;

    for (i = 0; i < 4; i++)
        if (strchr(champs[i], ';') || strchr(champs[i], '\n'))
            return "Le caractère ';' est interdit.";
    if (!v->id[0])                 return "L'identifiant est obligatoire.";
    if (!v->ville_dep[0] || !v->ville_arr[0])
                                   return "Choisissez les villes de départ et d'arrivée.";
    if (!strcmp(v->ville_dep, v->ville_arr))
                                   return "Les deux villes doivent être différentes.";
    if (!iata_valide(v->iata_dep) || !iata_valide(v->iata_arr))
                                   return "Code IATA : 3 lettres majuscules (ex : TUN).";
    if (jour(v->date) < 0)         return "Date invalide (JJ/MM/AAAA).";
    if (minutes(v->h_dep) < 0 || minutes(v->h_arr) < 0)
                                   return "Heure invalide (HH:MM).";
    if (vol_duree(v->h_dep, v->h_arr) == 0)
                                   return "La durée du vol ne peut pas être nulle.";
    if (v->passagers < 0)          return "Nombre de passagers invalide.";
    return NULL;
}

/* ---------- fichier ---------- */

/* Copie le champ suivant (jusqu'au ';') dans dest. */
static void champ(char **p, char *dest, size_t taille)
{
    size_t n = strcspn(*p, ";\r\n");
    snprintf(dest, taille, "%.*s", (int)n, *p);
    *p += n;
    if (**p == ';')
        (*p)++;
}

int vol_charger(Vol t[], int max)
{
    FILE *f = fopen(VOL_FICHIER, "r");
    char ligne[512], nombre[16], *p;
    int n = 0;

    if (!f)
        return 0;
    while (n < max && fgets(ligne, sizeof ligne, f)) {
        Vol *v = &t[n];
        p = ligne;
        champ(&p, v->id, sizeof v->id);
        champ(&p, nombre, sizeof nombre);      v->passagers = atoi(nombre);
        champ(&p, v->ville_dep, sizeof v->ville_dep);
        champ(&p, v->ville_arr, sizeof v->ville_arr);
        champ(&p, v->iata_dep, sizeof v->iata_dep);
        champ(&p, v->iata_arr, sizeof v->iata_arr);
        champ(&p, v->date, sizeof v->date);
        champ(&p, v->avion, sizeof v->avion);
        champ(&p, v->h_dep, sizeof v->h_dep);
        champ(&p, v->h_arr, sizeof v->h_arr);
        champ(&p, nombre, sizeof nombre);      v->annule = atoi(nombre);
        if (v->id[0])
            n++;
    }
    fclose(f);
    return n;
}

static const char *sauver(const Vol t[], int n)
{
    FILE *f = fopen(VOL_FICHIER ".tmp", "w");
    int i;

    if (!f)
        return "Impossible d'écrire le fichier des vols.";
    for (i = 0; i < n; i++)
        fprintf(f, "%s;%d;%s;%s;%s;%s;%s;%s;%s;%s;%d\n", t[i].id, t[i].passagers,
                t[i].ville_dep, t[i].ville_arr, t[i].iata_dep, t[i].iata_arr,
                t[i].date, t[i].avion, t[i].h_dep, t[i].h_arr, t[i].annule);
    if (fclose(f) != 0 || rename(VOL_FICHIER ".tmp", VOL_FICHIER) != 0)
        return "Impossible d'enregistrer le fichier des vols.";
    return NULL;
}

int vol_index(const Vol t[], int n, const char *id)
{
    int i;
    for (i = 0; i < n; i++)
        if (!strcmp(t[i].id, id))
            return i;
    return -1;
}

/* Un avion ne peut pas faire deux vols en même temps. */
static int avion_occupe(const Vol t[], int n, const Vol *v)
{
    long d1, f1, d2, f2;
    int i;

    if (!v->avion[0] || v->annule)
        return 0;
    d1 = jour(v->date) * 1440 + minutes(v->h_dep);
    f1 = d1 + vol_duree(v->h_dep, v->h_arr);
    for (i = 0; i < n; i++) {
        if (t[i].annule || !strcmp(t[i].id, v->id) || strcmp(t[i].avion, v->avion))
            continue;
        d2 = jour(t[i].date) * 1440 + minutes(t[i].h_dep);
        f2 = d2 + vol_duree(t[i].h_dep, t[i].h_arr);
        if (d1 < f2 && d2 < f1)
            return 1;
    }
    return 0;
}

/* ---------- opérations ---------- */

static Vol vols[VOL_MAX];

const char *vol_ajouter(const Vol *v)
{
    const char *err = valider(v);
    int n;

    if (err)                                return err;
    n = vol_charger(vols, VOL_MAX);
    if (n >= VOL_MAX)                       return "Fichier plein.";
    if (vol_index(vols, n, v->id) >= 0)     return "Cet identifiant existe déjà.";
    if (avion_occupe(vols, n, v))           return "Cet avion est déjà pris à cette heure.";
    vols[n] = *v;
    vols[n].annule = 0;
    return sauver(vols, n + 1);
}

const char *vol_modifier(const Vol *v)
{
    const char *err = valider(v);
    Vol nouveau = *v;
    int n, i;

    if (err)                                return err;
    n = vol_charger(vols, VOL_MAX);
    i = vol_index(vols, n, v->id);
    if (i < 0)                              return "Aucun vol avec cet identifiant.";
    nouveau.annule = vols[i].annule;        /* le statut ne change pas ici */
    if (avion_occupe(vols, n, &nouveau))    return "Cet avion est déjà pris à cette heure.";
    vols[i] = nouveau;
    return sauver(vols, n);
}

const char *vol_supprimer(const char *id)
{
    int n = vol_charger(vols, VOL_MAX), i = vol_index(vols, n, id);

    if (i < 0)
        return "Aucun vol avec cet identifiant.";
    for (; i < n - 1; i++)
        vols[i] = vols[i + 1];
    return sauver(vols, n - 1);
}

const char *vol_annuler(const char *id)
{
    int n = vol_charger(vols, VOL_MAX), i = vol_index(vols, n, id);

    if (i < 0)              return "Aucun vol avec cet identifiant.";
    if (vols[i].annule)     return "Ce vol est déjà annulé.";
    vols[i].annule = 1;
    return sauver(vols, n);
}

const char *vol_affecter(const char *id, const char *avion)
{
    int n = vol_charger(vols, VOL_MAX), i = vol_index(vols, n, id);
    Avion avions[AVION_MAX];
    int na, j;
    Vol essai;

    if (i < 0)              return "Aucun vol avec cet identifiant.";
    if (vols[i].annule)     return "Impossible : ce vol est annulé.";
    if (!avion[0] || strchr(avion, ';'))
                            return "Saisissez un avion valide.";

    /* 1) l'avion existe-t-il ? */
    na = avion_charger(avions, AVION_MAX);
    j  = avion_index(avions, na, avion);
    if (j < 0)              return "Aucun avion avec cet identifiant.";

    /* 2) la capacite est-elle suffisante ? */
    if (vols[i].passagers > avions[j].capacite)
                            return "Capacité de l'avion insuffisante pour ce vol.";

    essai = vols[i];
    snprintf(essai.avion, sizeof essai.avion, "%s", avion);
    if (avion_occupe(vols, n, &essai))
                            return "Cet avion est déjà pris à cette heure.";
    vols[i] = essai;
    return sauver(vols, n);
}

/* ---------- recherche et tri ---------- */

int vol_correspond(const Vol *v, const Filtre *f)
{
    int m = minutes(v->h_dep);

    if (f->id[0] && !strstr(v->id, f->id))                      return 0;
    if (f->ville_dep[0] && strcmp(v->ville_dep, f->ville_dep))  return 0;
    if (f->ville_arr[0] && strcmp(v->ville_arr, f->ville_arr))  return 0;
    if (f->date[0] && strcmp(v->date, f->date))                 return 0;
    if (f->statut == 1 && v->annule)                            return 0;
    if (f->statut == 2 && !v->annule)                           return 0;
    if (f->periode == 1 && m >= 12 * 60)                        return 0;
    if (f->periode == 2 && (m < 12 * 60 || m >= 18 * 60))       return 0;
    if (f->periode == 3 && m < 18 * 60)                         return 0;
    return 1;
}

static int critere_tri;

static int comparer(const void *a, const void *b)
{
    const Vol *x = a, *y = b;
    long p, q;

    switch (critere_tri) {
    case 1:  return strcmp(x->id, y->id);
    case 2:  return x->passagers - y->passagers;
    case 3:  return vol_duree(x->h_dep, x->h_arr) - vol_duree(y->h_dep, y->h_arr);
    default:
        p = jour(x->date) * 1440 + minutes(x->h_dep);
        q = jour(y->date) * 1440 + minutes(y->h_dep);
        return (p > q) - (p < q);
    }
}

void vol_trier(Vol t[], int n, int critere)
{
    critere_tri = critere;
    qsort(t, n, sizeof *t, comparer);
}
