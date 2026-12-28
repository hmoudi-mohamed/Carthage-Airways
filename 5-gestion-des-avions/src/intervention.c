#include <stdio.h>
#include "intervention.h"

static int lire(FILE *f, intervention *i)
{
    return fscanf(f, "%d %19s %d %d %d %d %d %d", &i->id, i->immatriculation,
                  &i->date.jour, &i->date.mois, &i->date.annee,
                  &i->type, &i->duree, &i->cout) == 8;
}

static void ecrire(FILE *f, intervention i)
{
    fprintf(f, "%d %s %d %d %d %d %d %d\n", i.id, i.immatriculation,
            i.date.jour, i.date.mois, i.date.annee, i.type, i.duree, i.cout);
}

intervention chercher_intervention(char *fichier, int id)
{
    intervention i;
    FILE *f = fopen(fichier, "r");
    if (f != NULL)
    {
        while (lire(f, &i))
            if (i.id == id)
            {
                fclose(f);
                return i;
            }
        fclose(f);
    }
    i.id = -1;
    return i;
}

int ajouter_intervention(char *fichier, intervention i)
{
    FILE *f;
    if (chercher_intervention(fichier, i.id).id != -1)
        return -1;
    f = fopen(fichier, "a");
    if (f == NULL)
        return 0;
    ecrire(f, i);
    fclose(f);
    return 1;
}

int modifier_intervention(char *fichier, int id, intervention nouv)
{
    intervention i;
    int trouve = 0;
    FILE *f, *f2;
    if (nouv.id != id && chercher_intervention(fichier, nouv.id).id != -1)
        return -1;
    f = fopen(fichier, "r");
    f2 = fopen("interv.tmp", "w");
    if (f != NULL && f2 != NULL)
    {
        while (lire(f, &i))
        {
            if (i.id == id)
            {
                ecrire(f2, nouv);
                trouve = 1;
            }
            else
                ecrire(f2, i);
        }
        fclose(f);
        fclose(f2);
        remove(fichier);
        rename("interv.tmp", fichier);
    }
    return trouve;
}

int supprimer_intervention(char *fichier, int id)
{
    intervention i;
    int trouve = 0;
    FILE *f, *f2;
    f = fopen(fichier, "r");
    f2 = fopen("interv.tmp", "w");
    if (f != NULL && f2 != NULL)
    {
        while (lire(f, &i))
        {
            if (i.id == id)
                trouve = 1;
            else
                ecrire(f2, i);
        }
        fclose(f);
        fclose(f2);
        remove(fichier);
        rename("interv.tmp", fichier);
    }
    return trouve;
}

int charger_interventions(char *fichier, intervention tab[], int max)
{
    int n = 0;
    FILE *f = fopen(fichier, "r");
    if (f == NULL)
        return 0;
    while (n < max && lire(f, &tab[n]))
        n++;
    fclose(f);
    return n;
}
