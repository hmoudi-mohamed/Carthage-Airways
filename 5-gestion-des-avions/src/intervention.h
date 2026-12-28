#ifndef INTERVENTION_H_INCLUDED
#define INTERVENTION_H_INCLUDED
#include "vol.h"   /* pour le type Date */

typedef struct
{
    int  id;
    char immatriculation[20];
    Date date;
    int  type;   /* 0:Revision 1:Reparation 2:Inspection 3:Remplacement */
    int  duree;  /* heures */
    int  cout;   /* DT */
} intervention;

int ajouter_intervention(char *, intervention);          /* 1 ok, -1 id existe, 0 erreur */
int modifier_intervention(char *, int, intervention);    /* 1 ok, -1 nouvel id existe, 0 introuvable */
int supprimer_intervention(char *, int);                 /* 1 ok, 0 introuvable */
intervention chercher_intervention(char *, int);         /* id = -1 si introuvable */
int charger_interventions(char *, intervention [], int); /* retourne le nombre lu */

#endif
