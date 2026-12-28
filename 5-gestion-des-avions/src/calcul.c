#include "calcul.h"
#include <string.h>

static int lire_avion(FILE * f, avion * a)
{
 return fscanf(f,"%19s %29s %29s %d %29s %d %d %d %d %d\n",a->immatriculation,a->modele,a->constructeur,&a->type,a->base,&a->jour,&a->mois,&a->annee,&a->capacite_max,&a->etat)==10;
}
static void ecrire_avion(FILE * f, avion a)
{
    fprintf(f,"%s %s %s %d %s %d %d %d %d %d\n",a.immatriculation,a.modele,a.constructeur,a.type,a.base,a.jour,a.mois,a.annee,a.capacite_max,a.etat);
}

static int lire_maint(FILE * f, maintenance * m)
{
 return fscanf(f,"%19s %d %d %d %d %d %d %d\n",m->immatriculation,&m->derniere_revision.jour,&m->derniere_revision.mois,&m->derniere_revision.annee,&m->prochaine_echeance.jour,&m->prochaine_echeance.mois,&m->prochaine_echeance.annee,&m->heures_vol)==8;
}
static void ecrire_maint(FILE * f, maintenance m)
{
    fprintf(f,"%s %d %d %d %d %d %d %d\n",m.immatriculation,m.derniere_revision.jour,m.derniere_revision.mois,m.derniere_revision.annee,m.prochaine_echeance.jour,m.prochaine_echeance.mois,m.prochaine_echeance.annee,m.heures_vol);
}
int date_valide(Date d)
{
    int jours[12]= {31,28,31,30,31,30,31,31,30,31,30,31};
    int bissextile;
    if(d.annee<1970 || d.annee>2100 || d.mois<1 || d.mois>12 || d.jour<1)
        return 0;
    bissextile=(d.annee%4==0 && d.annee%100!=0) || d.annee%400==0;
    if(d.mois==2 && bissextile)
        return d.jour<=29;
    return d.jour<=jours[d.mois-1];
}
long date_en_jours(Date d)
{
    long y=d.annee;
    long m=d.mois;
    if(m<=2)
    {
        y=y-1;
        m=m+12;
    }
    return 365*y+y/4-y/100+y/400+(153*(m-3)+2)/5+d.jour;
}
int places_disponibles(int capacite_max, int places_reservees)
{
    if(capacite_max<0 || places_reservees<0 || places_reservees>capacite_max)
        return -1;
    return capacite_max-places_reservees;
}

maintenance chercher_maintenance(char * filename, char * immat)
{
    maintenance m;
    int tr=0;
    FILE * f=fopen(filename, "r");
    if(f!=NULL)
    {
        while(tr==0 && lire_maint(f,&m))
        {
            if(strcmp(m.immatriculation,immat)==0)
                tr=1;
        }
        fclose(f);
    }
    if(tr==0)
    {
        m.immatriculation[0]='\0';
        m.heures_vol=-1;
    }
    return m;
}
int ajouter_maintenance(char * filename, maintenance m)
{
    maintenance test;
    FILE * f;
    test=chercher_maintenance(filename, m.immatriculation);
    if(test.heures_vol!=-1)
        return -1;
    f=fopen(filename, "a");
    if(f!=NULL)
    {
        ecrire_maint(f,m);
        fclose(f);
        return 1;
    }
    else return 0;
}
int modifier_maintenance(char * filename, char * immat, maintenance nouv)
{
    int tr=0;
    maintenance m;
    FILE * f=fopen(filename, "r");
    FILE * f2=fopen("nouv.txt", "w");
    if(f!=NULL && f2!=NULL)
    {
        while(lire_maint(f,&m))
        {
            if(strcmp(m.immatriculation,immat)==0)
            {
                ecrire_maint(f2,nouv);
                tr=1;
            }
            else
                ecrire_maint(f2,m);
        }
        fclose(f);
        fclose(f2);
        remove(filename);
        rename("nouv.txt", filename);
    }
    else
    {
        if(f!=NULL) fclose(f);
        if(f2!=NULL) fclose(f2);
    }
    return tr;
}
int supprimer_maintenance(char * filename, char * immat)
{
    int tr=0;
    maintenance m;
    FILE * f=fopen(filename, "r");
    FILE * f2=fopen("nouv.txt", "w");
    if(f!=NULL && f2!=NULL)
    {
        while(lire_maint(f,&m))
        {
            if(strcmp(m.immatriculation,immat)==0)
                tr=1;
            else
                ecrire_maint(f2,m);
        }
        fclose(f);
        fclose(f2);
        remove(filename);
        rename("nouv.txt", filename);
    }
    else
    {
        if(f!=NULL) fclose(f);
        if(f2!=NULL) fclose(f2);
    }
    return tr;
}
long jours_restants(maintenance m, Date aujourdhui)
{
    return date_en_jours(m.prochaine_echeance)-date_en_jours(aujourdhui);
}
int statut_maintenance(maintenance m, Date aujourdhui)
{
    long restants=jours_restants(m,aujourdhui);
    if(restants<=0)
        return 2;
    if(restants<=JOURS_ALERTE)
        return 1;
    return 0;
}
int appliquer_echeances(char * fichier_avions, char * fichier_maint, Date aujourdhui)
{
    int n=0;
    maintenance m;
    avion a;
    FILE * f=fopen(fichier_maint, "r");
    if(f==NULL)
        return 0;
    while(lire_maint(f,&m))
    {
        if(statut_maintenance(m,aujourdhui)==2)
        {
            a=chercher(fichier_avions, m.immatriculation);
            if(a.capacite_max!=-1 && a.etat==0)
            {
                a.etat=1;
                if(modifier(fichier_avions, m.immatriculation, a)==1)
                    n++;
            }
        }
    }
    fclose(f);
    return n;
}
int alertes_maintenance(char * fichier_maint, Date aujourdhui, char * fichier_sortie)
{
    int n=0;
    maintenance m;
    FILE * f=fopen(fichier_maint, "r");
    FILE * f2=fopen(fichier_sortie, "w");
    if(f!=NULL && f2!=NULL)
    {
        while(lire_maint(f,&m))
        {
            if(statut_maintenance(m,aujourdhui)!=0)
            {
                ecrire_maint(f2,m);
                n++;
            }
        }
    }
    if(f!=NULL) fclose(f);
    if(f2!=NULL) fclose(f2);
    return n;
}
int ajouter_heures_vol(char * filename, char * immat, int heures)
{
    maintenance m;
    if(heures<0)
        return -1;
    m=chercher_maintenance(filename, immat);
    if(m.heures_vol==-1)
        return -1;
    m.heures_vol=m.heures_vol+heures;
    if(modifier_maintenance(filename, immat, m)!=1)
        return -1;
    return m.heures_vol;
}


#define MAX_VOLS 500


static long debut_vol(Vol v)
{
    return date_en_jours(v.date)*1440L+v.hDep.h*60+v.hDep.m;
}
static long fin_vol(Vol v)
{
    return date_en_jours(v.date)*1440L+v.hArr.h*60+v.hArr.m;
}

static int chevauchent(Vol a, Vol b)
{
    return debut_vol(a)<fin_vol(b)+MARGE_ROTATION && debut_vol(b)<fin_vol(a)+MARGE_ROTATION;
}
int avion_disponible(char * fichier_vols, char * fichier_maint, avion a, Vol v)
{
    Vol tab[MAX_VOLS];
    int n, i;
    maintenance m;
    if(a.etat!=0)
        return 0;
    m=chercher_maintenance(fichier_maint, a.immatriculation);
    if(m.heures_vol!=-1 && statut_maintenance(m,v.date)==2)
        return 0;
    n=filtrer_vols(fichier_vols, "", "", tab, MAX_VOLS);
    for(i=0; i<n; i++)
    {
        if(tab[i].id!=v.id && strcmp(tab[i].avion,a.immatriculation)==0 && chevauchent(tab[i],v))
            return 0;
    }
    return 1;
}
int avions_disponibles(char * fichier_avions, char * fichier_vols, char * fichier_maint, int id_vol, char * fichier_sortie)
{
    int n=0;
    Vol v;
    avion a;
    FILE * f;
    FILE * f2;
    v=chercher_vol(fichier_vols, id_vol);
    if(v.id==-1)
        return -1;
    f=fopen(fichier_avions, "r");
    f2=fopen(fichier_sortie, "w");
    if(f!=NULL && f2!=NULL)
    {
        while(lire_avion(f,&a))
        {
            if(a.capacite_max>=v.nbPassagers && avion_disponible(fichier_vols, fichier_maint, a, v))
            {
                ecrire_avion(f2,a);
                n++;
            }
        }
    }
    if(f!=NULL) fclose(f);
    if(f2!=NULL) fclose(f2);
    return n;
}
int affecter_avion_disponible(char * fichier_vols, char * fichier_avions, char * fichier_maint, int id_vol, char * immat)
{
    Vol v;
    avion a;
    v=chercher_vol(fichier_vols, id_vol);
    if(v.id==-1)
        return 0;
    a=chercher(fichier_avions, immat);
    if(a.capacite_max==-1)
        return -2;
    if(avion_disponible(fichier_vols, fichier_maint, a, v)==0)
        return -3;
    return affecter_avion(fichier_vols, id_vol, a.immatriculation, a.capacite_max);
}
