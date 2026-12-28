#ifndef CALCUL_H_INCLUDED
#define CALCUL_H_INCLUDED
#include <stdio.h>
#include "avion.h"
#include "vol.h"
#define JOURS_ALERTE 30      
#define MARGE_ROTATION 30   

typedef struct
{
    char immatriculation[20];
    Date derniere_revision;
    Date prochaine_echeance;
    int heures_vol;                 
} maintenance;

int date_valide(Date );                   
long date_en_jours(Date ); 
int places_disponibles(int , int );                
int avion_disponible(char * , char * , avion , Vol );
int avions_disponibles(char * , char * , char * , int , char * );
int affecter_avion_disponible(char * , char * , char * , int , char * );
int ajouter_maintenance(char * , maintenance );
int modifier_maintenance(char * , char * , maintenance );
int supprimer_maintenance(char * , char * );
maintenance chercher_maintenance(char * , char * );
long jours_restants(maintenance , Date );
int statut_maintenance(maintenance , Date );
int appliquer_echeances(char * , char * , Date );
int alertes_maintenance(char * , Date , char * );
int ajouter_heures_vol(char * , char * , int );

#endif 
