#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <gtk/gtk.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "avion.h"
#include "vol.h"
#include "calcul.h"
#include "intervention.h"

void retour_menu(GtkWidget *fenetre);

/* ===== variables globales ===== */
char immat_select[20] = "";   /* avion choisi par double clic dans la liste   */
char immat_dispo[20] = "";    /* avion choisi dans la liste des disponibles   */
int id_interv = 0;            /* intervention choisie par double clic         */
int tri = 1;                  /* 1 : A->Z, 2 : Z->A                           */
char filtre_interv[20] = "";

/* ================= petites fonctions ================= */

void afficher_message(GtkWidget *objet, char texte[])
{
    gtk_label_set_text(GTK_LABEL(lookup_widget(objet, "label_message")), texte);
}

int confirmer_suppression(void)
{
    GtkWidget *dialog_confirmation;
    int response;
    dialog_confirmation = create_dialog_confirmation();
    gtk_widget_show(dialog_confirmation);
    response = gtk_dialog_run(GTK_DIALOG(dialog_confirmation));
    gtk_widget_destroy(dialog_confirmation);
    return response == GTK_RESPONSE_YES;
}

/* les fichiers sont separes par des espaces : ' ' devient '_' */
void remplacer(char ch[], char ancien, char nouveau)
{
    int i;
    for (i = 0; ch[i] != '\0'; i++)
        if (ch[i] == ancien)
            ch[i] = nouveau;
}

void lire_entry(GtkWidget *objet, char nom[], char ch[], int taille)
{
    GtkWidget *input = lookup_widget(objet, nom);
    strncpy(ch, gtk_entry_get_text(GTK_ENTRY(input)), taille - 1);
    ch[taille - 1] = '\0';
    remplacer(ch, ' ', '_');
}

void ecrire_entry(GtkWidget *objet, char nom[], char ch[])
{
    char texte[50];
    strcpy(texte, ch);
    if (strcmp(texte, "-") == 0)
        strcpy(texte, "");
    remplacer(texte, '_', ' ');
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(objet, nom)), texte);
}

int lire_spin(GtkWidget *objet, char nom[])
{
    return gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(lookup_widget(objet, nom)));
}

void ecrire_spin(GtkWidget *objet, char nom[], int valeur)
{
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(objet, nom)), valeur);
}

void ecrire_label(GtkWidget *objet, char nom[], char texte[])
{
    gtk_label_set_text(GTK_LABEL(lookup_widget(objet, nom)), texte);
}

void ecrire_nombre(GtkWidget *objet, char nom[], int n)
{
    char texte[20];
    sprintf(texte, "%d", n);
    ecrire_label(objet, nom, texte);
}

void lire_combo(GtkWidget *objet, char nom[], char ch[])
{
    GtkWidget *combo = lookup_widget(objet, nom);
    char *choix = gtk_combo_box_get_active_text(GTK_COMBO_BOX(combo));
    if (choix == NULL)
        strcpy(ch, "");
    else
        strcpy(ch, choix);
}

void choisir_combo(GtkWidget *objet, char nom[], int i)
{
    gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(objet, nom)), i);
}

void nom_type(int type, char ch[])
{
    if (type == 0)      strcpy(ch, "Court-courrier");
    else if (type == 1) strcpy(ch, "Moyen-courrier");
    else if (type == 2) strcpy(ch, "Long-courrier");
    else                strcpy(ch, "Cargo");
}

int numero_type(char ch[])
{
    if (strcmp(ch, "Court-courrier") == 0) return 0;
    if (strcmp(ch, "Moyen-courrier") == 0) return 1;
    if (strcmp(ch, "Long-courrier") == 0)  return 2;
    if (strcmp(ch, "Cargo") == 0)          return 3;
    return -1;
}

void nom_etat(int etat, char ch[])
{
    if (etat == 0)      strcpy(ch, "Opérationnel");
    else if (etat == 1) strcpy(ch, "En maintenance");
    else                strcpy(ch, "Hors service");
}

void nom_intervention(int type, char ch[])
{
    if (type == 0)      strcpy(ch, "Révision");
    else if (type == 1) strcpy(ch, "Réparation");
    else if (type == 2) strcpy(ch, "Inspection");
    else                strcpy(ch, "Remplacement de pièce");
}

int numero_intervention(char ch[])
{
    int i;
    char nom[40];
    for (i = 0; i < 4; i++)
    {
        nom_intervention(i, nom);
        if (strcmp(ch, nom) == 0)
            return i;
    }
    return -1;
}

Date aujourd_hui(void)
{
    Date d;
    time_t t = time(NULL);
    struct tm *p = localtime(&t);
    d.jour = p->tm_mday;
    d.mois = p->tm_mon + 1;
    d.annee = p->tm_year + 1900;
    return d;
}

/* ================= lecture des avions ================= */

int charger_avions(avion tab[])
{
    int n = 0;
    avion a;
    FILE *f = fopen("avion.txt", "r");
    if (f != NULL)
    {
        while (n < 100 && fscanf(f, "%19s %29s %29s %d %29s %d %d %d %d %d", a.immatriculation,
                                 a.modele, a.constructeur, &a.type, a.base, &a.jour, &a.mois,
                                 &a.annee, &a.capacite_max, &a.etat) == 10)
        {
            tab[n] = a;
            n++;
        }
        fclose(f);
    }
    return n;
}

/* reservations non annulees d'un vol (statut 2 = annulee) */
int compter_reservations(char *fichier, char *id_vol)
{
    char id[20], passager[20], vol[20];
    int j, m, an, classe, rang, lettre, statut, repas, pmr, bagages, n = 0;
    float prix;
    FILE *f = fopen(fichier, "r");

    if (f == NULL)
        return 0;
    while (fscanf(f, "%19s %19s %19s %d %d %d %d %d %d %d %d %d %d %f",
                  id, passager, vol, &j, &m, &an, &classe, &rang, &lettre,
                  &statut, &repas, &pmr, &bagages, &prix) == 14)
        if (strcmp(vol, id_vol) == 0 && statut != 2)
            n++;
    fclose(f);
    return n;
}

/* places reservees sur le premier vol affecte a cet avion */
int places_reservees(char immat[])
{
    Vol v[100];
    int i, n;
    char id_vol[20];

    n = filtrer_vols("vols.txt", "", "", v, 100);
    for (i = 0; i < n; i++)
        if (strcmp(v[i].avion, immat) == 0)
        {
            sprintf(id_vol, "%d", v[i].id);
            return compter_reservations("reservations.txt", id_vol);
        }
    return 0;
}

/* critere : texte du combobox ; retourne 1 si l'avion correspond */
int correspond(avion a, char critere[], char texte[])
{
    char etat[30];
    if (strlen(texte) == 0)
        return 1;
    if (strcmp(critere, "Modèle") == 0)
        return strstr(a.modele, texte) != NULL;
    if (strcmp(critere, "Constructeur") == 0)
        return strstr(a.constructeur, texte) != NULL;
    if (strcmp(critere, "État") == 0)
    {
        nom_etat(a.etat, etat);
        remplacer(etat, ' ', '_');
        return strstr(etat, texte) != NULL;
    }
    return strstr(a.immatriculation, texte) != NULL;
}

/* ================= TreeView ================= */

void afficher_avions(GtkWidget *liste, avion tab[], int n)
{
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *column;
    GtkListStore *store;
    GtkTreeIter iter;
    char *titres[8] = {"Immatriculation", "Modèle", "Constructeur", "Type", "Base",
                       "Mise en service", "Capacité", "État"};
    char modele[30], constructeur[30], base[30], type[30], etat[30], date[40], cap[20];
    int i;

    if (gtk_tree_view_get_model(GTK_TREE_VIEW(liste)) == NULL)
    {
        for (i = 0; i < 8; i++)
        {
            renderer = gtk_cell_renderer_text_new();
            column = gtk_tree_view_column_new_with_attributes(titres[i], renderer, "text", i, NULL);
            gtk_tree_view_append_column(GTK_TREE_VIEW(liste), column);
        }
    }
    store = gtk_list_store_new(8, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                               G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    for (i = 0; i < n; i++)
    {
        strcpy(modele, tab[i].modele);
        remplacer(modele, '_', ' ');
        strcpy(constructeur, tab[i].constructeur);
        remplacer(constructeur, '_', ' ');
        strcpy(base, tab[i].base);
        remplacer(base, '_', ' ');
        nom_type(tab[i].type, type);
        nom_etat(tab[i].etat, etat);
        sprintf(date, "%02d/%02d/%d", tab[i].jour, tab[i].mois, tab[i].annee);
        sprintf(cap, "%d", tab[i].capacite_max);

        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter, 0, tab[i].immatriculation, 1, modele, 2, constructeur,
                           3, type, 4, base, 5, date, 6, cap, 7, etat, -1);
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(liste), GTK_TREE_MODEL(store));
    g_object_unref(store);
}

/* liste administrateur : recherche, filtres et tri */
void actualiser_avions(GtkWidget *objet)
{
    avion tab[100], res[100], aux;
    int n, i, j, m = 0, test, type;
    char critere[30], texte[30], f_type[30], f_etat[30], etat[30], message[50];
    GtkWidget *check = lookup_widget(objet, "check_maintenance");

    lire_combo(objet, "combo_critere_recherche", critere);
    lire_entry(objet, "entry_recherche", texte, 30);
    lire_combo(objet, "combo_filtre_type", f_type);
    lire_combo(objet, "combo_filtre_etat", f_etat);
    type = numero_type(f_type);   /* -1 : Tout */

    n = charger_avions(tab);
    for (i = 0; i < n; i++)
    {
        test = correspond(tab[i], critere, texte);
        if (type != -1 && tab[i].type != type)
            test = 0;
        nom_etat(tab[i].etat, etat);
        if (strcmp(f_etat, "") != 0 && strcmp(f_etat, "Tous") != 0 && strcmp(f_etat, etat) != 0)
            test = 0;
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(check)) && tab[i].etat != 1)
            test = 0;
        if (test)
        {
            res[m] = tab[i];
            m++;
        }
    }
    /* tri a bulles par modele */
    for (i = 0; i < m - 1; i++)
        for (j = 0; j < m - 1 - i; j++)
            if ((tri == 1 && strcmp(res[j].modele, res[j + 1].modele) > 0) ||
                    (tri == 2 && strcmp(res[j].modele, res[j + 1].modele) < 0))
            {
                aux = res[j];
                res[j] = res[j + 1];
                res[j + 1] = aux;
            }
    afficher_avions(lookup_widget(objet, "treeview_avions"), res, m);
    sprintf(message, "%d avion(s) affiché(s)", m);
    ecrire_label(objet, "label_compteur", message);
    strcpy(immat_select, "");
}

void actualiser_stats(GtkWidget *objet)
{
    avion tab[100];
    int n, i, total = 0, reservees = 0;
    int etat[3] = {0, 0, 0}, type[4] = {0, 0, 0, 0};
    char texte[30];
    float taux = 0;

    n = charger_avions(tab);
    for (i = 0; i < n; i++)
    {
        if (tab[i].etat >= 0 && tab[i].etat < 3)
            etat[tab[i].etat]++;
        if (tab[i].type >= 0 && tab[i].type < 4)
            type[tab[i].type]++;
        total = total + tab[i].capacite_max;
        reservees = reservees + places_reservees(tab[i].immatriculation);
    }
    ecrire_nombre(objet, "label_stat_total", n);
    ecrire_nombre(objet, "label_stat_operationnels", etat[0]);
    ecrire_nombre(objet, "label_stat_en_maintenance", etat[1]);
    ecrire_nombre(objet, "label_stat_hors_service", etat[2]);
    ecrire_nombre(objet, "label_stat_court_courrier", type[0]);
    ecrire_nombre(objet, "label_stat_moyen_courrier", type[1]);
    ecrire_nombre(objet, "label_stat_long_courrier", type[2]);
    ecrire_nombre(objet, "label_stat_cargo", type[3]);
    ecrire_nombre(objet, "label_stat_capacite_totale", total);
    ecrire_nombre(objet, "label_stat_places_reservees", reservees);
    ecrire_nombre(objet, "label_stat_places_disponibles", total - reservees);
    if (n > 0)
        ecrire_nombre(objet, "label_stat_capacite_moyenne", total / n);
    else
        ecrire_nombre(objet, "label_stat_capacite_moyenne", 0);
    if (total > 0)
        taux = 100.0 * reservees / total;
    sprintf(texte, "%.1f %%", taux);
    ecrire_label(objet, "label_stat_taux_occupation", texte);
}

void actualiser_maint(GtkWidget *objet)
{
    GtkWidget *liste = lookup_widget(objet, "treeview_maintenance");
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *column;
    GtkListStore *store;
    GtkTreeIter iter;
    char *titres[6] = {"Immatriculation", "Dernière révision", "Prochaine échéance",
                       "Heures de vol", "Jours restants", "Statut"};
    char d1[40], d2[40], heures[20], jours[20], statut[30], texte[50];
    avion tab[100];
    maintenance m;
    int n, i, s, alertes = 0;

    if (gtk_tree_view_get_model(GTK_TREE_VIEW(liste)) == NULL)
    {
        for (i = 0; i < 6; i++)
        {
            renderer = gtk_cell_renderer_text_new();
            column = gtk_tree_view_column_new_with_attributes(titres[i], renderer, "text", i, NULL);
            gtk_tree_view_append_column(GTK_TREE_VIEW(liste), column);
        }
    }
    store = gtk_list_store_new(6, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                               G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    n = charger_avions(tab);
    for (i = 0; i < n; i++)
    {
        m = chercher_maintenance("maintenance.txt", tab[i].immatriculation);
        if (m.heures_vol != -1)
        {
            s = statut_maintenance(m, aujourd_hui());
            if (s == 0)
                strcpy(statut, "OK");
            else if (s == 1)
                strcpy(statut, "Échéance proche");
            else
                strcpy(statut, "ÉCHUE");
            if (s != 0)
                alertes++;
            sprintf(d1, "%02d/%02d/%d", m.derniere_revision.jour, m.derniere_revision.mois,
                    m.derniere_revision.annee);
            sprintf(d2, "%02d/%02d/%d", m.prochaine_echeance.jour, m.prochaine_echeance.mois,
                    m.prochaine_echeance.annee);
            sprintf(heures, "%d", m.heures_vol);
            sprintf(jours, "%ld", jours_restants(m, aujourd_hui()));
            gtk_list_store_append(store, &iter);
            gtk_list_store_set(store, &iter, 0, m.immatriculation, 1, d1, 2, d2,
                               3, heures, 4, jours, 5, statut, -1);
        }
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(liste), GTK_TREE_MODEL(store));
    g_object_unref(store);
    sprintf(texte, "%d alerte(s) de maintenance", alertes);
    ecrire_label(objet, "label_maint_alerte", texte);
}

void actualiser_interv(GtkWidget *objet)
{
    GtkWidget *liste = lookup_widget(objet, "treeview_interventions");
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *column;
    GtkListStore *store;
    GtkTreeIter iter;
    char *titres[6] = {"Identifiant", "Avion", "Date", "Type", "Durée (h)", "Coût (DT)"};
    char id[20], date[40], type[40], duree[20], cout[20], texte[50];
    intervention tab[100];
    int n, i, total = 0;

    if (gtk_tree_view_get_model(GTK_TREE_VIEW(liste)) == NULL)
    {
        for (i = 0; i < 6; i++)
        {
            renderer = gtk_cell_renderer_text_new();
            column = gtk_tree_view_column_new_with_attributes(titres[i], renderer, "text", i, NULL);
            gtk_tree_view_append_column(GTK_TREE_VIEW(liste), column);
        }
    }
    store = gtk_list_store_new(6, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                               G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    n = charger_interventions("interventions.txt", tab, 100);
    for (i = 0; i < n; i++)
    {
        if (strcmp(filtre_interv, "") == 0 || strcmp(filtre_interv, tab[i].immatriculation) == 0)
        {
            sprintf(id, "%d", tab[i].id);
            sprintf(date, "%02d/%02d/%d", tab[i].date.jour, tab[i].date.mois, tab[i].date.annee);
            nom_intervention(tab[i].type, type);
            sprintf(duree, "%d", tab[i].duree);
            sprintf(cout, "%d", tab[i].cout);
            total = total + tab[i].cout;
            gtk_list_store_append(store, &iter);
            gtk_list_store_set(store, &iter, 0, id, 1, tab[i].immatriculation, 2, date,
                               3, type, 4, duree, 5, cout, -1);
        }
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(liste), GTK_TREE_MODEL(store));
    g_object_unref(store);
    sprintf(texte, "Coût total : %d DT", total);
    ecrire_label(objet, "label_interv_total", texte);
    id_interv = 0;
}

void actualiser_admin(GtkWidget *objet)
{
    appliquer_echeances("avion.txt", "maintenance.txt", aujourd_hui());
    actualiser_avions(objet);
    actualiser_stats(objet);
    actualiser_maint(objet);
    actualiser_interv(objet);
}

void actualiser_pn(GtkWidget *objet)
{
    avion tab[100], res[100];
    int n, i, m = 0;
    char critere[30], texte[30], message[50];

    lire_combo(objet, "combo_pn_critere", critere);
    lire_entry(objet, "entry_pn_recherche", texte, 30);
    n = charger_avions(tab);
    for (i = 0; i < n; i++)
        if (correspond(tab[i], critere, texte))
        {
            res[m] = tab[i];
            m++;
        }
    afficher_avions(lookup_widget(objet, "treeview_pn"), res, m);
    sprintf(message, "%d avion(s)", m);
    ecrire_label(objet, "label_pn_compteur", message);
}

/* texte de la 1ere colonne de la ligne double-cliquee */
int ligne_cliquee(GtkTreeView *treeview, GtkTreePath *path, char ch[])
{
    GtkTreeIter iter;
    gchar *valeur;
    GtkTreeModel *model = gtk_tree_view_get_model(treeview);
    if (gtk_tree_model_get_iter(model, &iter, path))
    {
        gtk_tree_model_get(model, &iter, 0, &valeur, -1);
        strncpy(ch, valeur, 19);
        ch[19] = '\0';
        return 1;
    }
    return 0;
}

/* ================= fenetres ================= */

gboolean on_fenetre_delete_event(GtkWidget *objet, GdkEvent *event, gpointer user_data)
{
    gtk_main_quit();
    return FALSE;
}

void retour_menu(GtkWidget *fenetre)
{
    GtkWidget *menu = create_fenetre_admin();
    gtk_widget_show(menu);
    gtk_widget_destroy(fenetre);
}

void retour_accueil(GtkWidget *fenetre)
{
    GtkWidget *accueil = create_fenetre_accueil();
    gtk_widget_show(accueil);
    gtk_widget_destroy(fenetre);
}

/* bouton "Retour au menu" de la gestion des avions */
void on_btn_deconnexion_clicked(GtkWidget *objet, gpointer user_data)
{
    retour_menu(lookup_widget(objet, "fenetre_avions"));
}

void on_btn_pn_deconnexion_clicked(GtkWidget *objet, gpointer user_data)
{
    retour_accueil(lookup_widget(objet, "fenetre_avions_pn"));
}

/* ================= onglet Avions ================= */

/* lit le formulaire ; retourne 0 si la saisie est incomplete */
int lire_formulaire(GtkWidget *objet, avion *a)
{
    char type[30];
    Date d;

    lire_entry(objet, "entry_immatriculation", a->immatriculation, 20);
    lire_entry(objet, "entry_modele", a->modele, 30);
    lire_entry(objet, "entry_constructeur", a->constructeur, 30);
    lire_entry(objet, "entry_base", a->base, 30);
    lire_combo(objet, "combo_type_avion", type);
    a->type = numero_type(type);
    a->jour = lire_spin(objet, "spin_service_jour");
    a->mois = lire_spin(objet, "spin_service_mois");
    a->annee = lire_spin(objet, "spin_service_annee");
    a->capacite_max = lire_spin(objet, "spin_capacite");
    a->etat = 0;
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(objet, "btn_maintenance"))))
        a->etat = 1;
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(objet, "btn_horsservice"))))
        a->etat = 2;

    if (strlen(a->immatriculation) == 0 || strlen(a->modele) == 0 || a->type == -1)
    {
        afficher_message(objet, "Remplissez : immatriculation, modèle et type.");
        return 0;
    }
    d.jour = a->jour;
    d.mois = a->mois;
    d.annee = a->annee;
    if (date_valide(d) == 0)
    {
        afficher_message(objet, "Date de mise en service invalide.");
        return 0;
    }
    if (date_en_jours(d) > date_en_jours(aujourd_hui()))
    {
        afficher_message(objet, "La date de mise en service est dans le futur.");
        return 0;
    }
    if (strlen(a->constructeur) == 0)
        strcpy(a->constructeur, "-");
    return 1;
}

void vider_formulaire(GtkWidget *objet)
{
    ecrire_entry(objet, "entry_immatriculation", "");
    ecrire_entry(objet, "entry_modele", "");
    ecrire_entry(objet, "entry_constructeur", "");
    ecrire_entry(objet, "entry_base", "");
    choisir_combo(objet, "combo_type_avion", 0);
    ecrire_spin(objet, "spin_service_jour", 8);
    ecrire_spin(objet, "spin_service_mois", 1);
    ecrire_spin(objet, "spin_service_annee", 2022);
    ecrire_spin(objet, "spin_capacite", 92);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(objet, "btn_operationnel")), TRUE);
    strcpy(immat_select, "");
}

void on_btn_ajouter_clicked(GtkWidget *objet, gpointer user_data)
{
    avion a;
    int r;
    if (lire_formulaire(objet, &a) == 0)
        return;
    r = ajouter("avion.txt", a);
    if (r == 1)
    {
        vider_formulaire(objet);
        actualiser_admin(objet);
        afficher_message(objet, "Avion ajouté avec succès.");
    }
    else if (r == -1)
        afficher_message(objet, "Cette immatriculation existe déjà.");
    else
        afficher_message(objet, "Échec de l'ajout.");
}

/* apres modification ou suppression : mettre a jour les autres fichiers */
void maj_vols(char ancien[], char nouveau[])
{
    Vol v[100];
    int i, n;
    n = filtrer_vols("vols.txt", "", "", v, 100);
    for (i = 0; i < n; i++)
        if (strcmp(v[i].avion, ancien) == 0)
        {
            strcpy(v[i].avion, nouveau);
            modifier_vol("vols.txt", v[i].id, v[i]);
        }
}

void maj_immatriculation(char ancien[], char nouveau[])
{
    maintenance m;
    intervention t[100];
    int i, n;

    maj_vols(ancien, nouveau);
    m = chercher_maintenance("maintenance.txt", ancien);
    if (m.heures_vol != -1)
    {
        strcpy(m.immatriculation, nouveau);
        modifier_maintenance("maintenance.txt", ancien, m);
    }
    n = charger_interventions("interventions.txt", t, 100);
    for (i = 0; i < n; i++)
        if (strcmp(t[i].immatriculation, ancien) == 0)
        {
            strcpy(t[i].immatriculation, nouveau);
            modifier_intervention("interventions.txt", t[i].id, t[i]);
        }
}

void on_btn_modifier_clicked(GtkWidget *objet, gpointer user_data)
{
    avion a;
    char ancien[20];
    int r;
    if (lire_formulaire(objet, &a) == 0)
        return;
    if (strlen(immat_select) > 0)
        strcpy(ancien, immat_select);
    else
        strcpy(ancien, a.immatriculation);
    r = modifier("avion.txt", ancien, a);
    if (r == 1)
    {
        if (strcmp(ancien, a.immatriculation) != 0)
            maj_immatriculation(ancien, a.immatriculation);
        actualiser_admin(objet);
        afficher_message(objet, "Avion modifié avec succès.");
    }
    else if (r == -1)
        afficher_message(objet, "La nouvelle immatriculation existe déjà.");
    else
        afficher_message(objet, "Avion introuvable.");
}

void on_btn_supprimer_clicked(GtkWidget *objet, gpointer user_data)
{
    char immat[20];
    if (strlen(immat_select) > 0)
        strcpy(immat, immat_select);
    else
        lire_entry(objet, "entry_immatriculation", immat, 20);
    if (chercher("avion.txt", immat).capacite_max == -1)
    {
        afficher_message(objet, "Double-cliquez sur un avion ou saisissez son immatriculation.");
        return;
    }
    if (confirmer_suppression())
    {
        supprimer("avion.txt", immat);
        maj_vols(immat, "NONE");
        supprimer_maintenance("maintenance.txt", immat);
        vider_formulaire(objet);
        actualiser_admin(objet);
        afficher_message(objet, "Avion supprimé.");
    }
}

void on_btn_vider_clicked(GtkWidget *objet, gpointer user_data)
{
    vider_formulaire(objet);
    afficher_message(objet, "");
}

/* double clic : remplir le formulaire */
void on_treeview_avions_row_activated(GtkTreeView *treeview, GtkTreePath *path,
                                      GtkTreeViewColumn *column, gpointer user_data)
{
    GtkWidget *objet = GTK_WIDGET(treeview);
    char immat[20];
    avion a;

    if (ligne_cliquee(treeview, path, immat) == 0)
        return;
    a = chercher("avion.txt", immat);
    if (a.capacite_max == -1)
        return;
    strcpy(immat_select, immat);
    ecrire_entry(objet, "entry_immatriculation", a.immatriculation);
    ecrire_entry(objet, "entry_modele", a.modele);
    ecrire_entry(objet, "entry_constructeur", a.constructeur);
    ecrire_entry(objet, "entry_base", a.base);
    choisir_combo(objet, "combo_type_avion", a.type);
    ecrire_spin(objet, "spin_service_jour", a.jour);
    ecrire_spin(objet, "spin_service_mois", a.mois);
    ecrire_spin(objet, "spin_service_annee", a.annee);
    ecrire_spin(objet, "spin_capacite", a.capacite_max);
    if (a.etat == 1)
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(objet, "btn_maintenance")), TRUE);
    else if (a.etat == 2)
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(objet, "btn_horsservice")), TRUE);
    else
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(objet, "btn_operationnel")), TRUE);
}

void on_btn_rechercher_clicked(GtkWidget *objet, gpointer user_data)
{
    actualiser_avions(objet);
}

void on_btn_reinitialiser_clicked(GtkWidget *objet, gpointer user_data)
{
    ecrire_entry(objet, "entry_recherche", "");
    choisir_combo(objet, "combo_critere_recherche", 0);
    choisir_combo(objet, "combo_filtre_type", 0);
    choisir_combo(objet, "combo_filtre_etat", 0);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(objet, "check_maintenance")), FALSE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(objet, "radio_croissant")), TRUE);
    actualiser_avions(objet);
}

void on_spin_capacite_value_changed(GtkWidget *objet, gpointer user_data)
{
    /* la valeur est lue lors de l'ajout ou de la modification */
}

void on_radio_croissant_toggled(GtkWidget *objet, gpointer user_data)
{
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(objet)))
    {
        tri = 1;
        actualiser_avions(objet);
    }
}

void on_radio_decroissant_toggled(GtkWidget *objet, gpointer user_data)
{
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(objet)))
    {
        tri = 2;
        actualiser_avions(objet);
    }
}

void on_combo_filtre_type_changed(GtkWidget *objet, gpointer user_data)
{
    actualiser_avions(objet);
}

void on_combo_filtre_etat_changed(GtkWidget *objet, gpointer user_data)
{
    actualiser_avions(objet);
}

void on_check_maintenance_toggled(GtkWidget *objet, gpointer user_data)
{
    actualiser_avions(objet);
}

void on_btn_actualiser_stats_clicked(GtkWidget *objet, gpointer user_data)
{
    actualiser_stats(objet);
}

/* ================= Disponibilite ================= */

void calcul_places(GtkWidget *objet, int capacite, int reservees)
{
    int dispo = places_disponibles(capacite, reservees);
    ecrire_nombre(objet, "label_places_capacite", capacite);
    ecrire_nombre(objet, "label_places_reservees", reservees);
    if (dispo == -1)
        ecrire_label(objet, "label_places_disponibles", "-");
    else
        ecrire_nombre(objet, "label_places_disponibles", dispo);
}

int lire_id_vol(GtkWidget *objet)
{
    char texte[20];
    int id;
    lire_entry(objet, "entry_id_vol", texte, 20);
    id = atoi(texte);
    if (id <= 0)
        afficher_message(objet, "Saisissez un identifiant de vol.");
    return id;
}

/* le vol de vols.txt s'il existe, sinon le creneau du formulaire */
Vol vol_courant(GtkWidget *objet, int id)
{
    Vol v = chercher_vol("vols.txt", id);
    if (v.id != -1)
    {
        ecrire_spin(objet, "spin_depart_jour", v.date.jour);
        ecrire_spin(objet, "spin_depart_mois", v.date.mois);
        ecrire_spin(objet, "spin_depart_annee", v.date.annee);
        ecrire_spin(objet, "spin_depart_heure", v.hDep.h);
        ecrire_spin(objet, "spin_depart_minute", v.hDep.m);
        ecrire_spin(objet, "spin_arrivee_heure", v.hArr.h);
        ecrire_spin(objet, "spin_arrivee_minute", v.hArr.m);
    }
    else
    {
        v.id = id;
        v.date.jour = lire_spin(objet, "spin_depart_jour");
        v.date.mois = lire_spin(objet, "spin_depart_mois");
        v.date.annee = lire_spin(objet, "spin_depart_annee");
        v.hDep.h = lire_spin(objet, "spin_depart_heure");
        v.hDep.m = lire_spin(objet, "spin_depart_minute");
        v.hArr.h = lire_spin(objet, "spin_arrivee_heure");
        v.hArr.m = lire_spin(objet, "spin_arrivee_minute");
        v.nbPassagers = 0;
    }
    return v;
}

void lister_disponibles(GtkWidget *objet, Vol v)
{
    avion tab[100], res[100];
    int n, i, m = 0;
    char texte[100];
    n = charger_avions(tab);
    for (i = 0; i < n; i++)
        if (tab[i].capacite_max >= v.nbPassagers &&
                avion_disponible("vols.txt", "maintenance.txt", tab[i], v))
        {
            res[m] = tab[i];
            m++;
        }
    afficher_avions(lookup_widget(objet, "treeview_dispo"), res, m);
    sprintf(texte, "Vol %d : %d avion(s) disponible(s)", v.id, m);
    ecrire_label(objet, "label_dispo_info", texte);
    strcpy(immat_dispo, "");
}

void on_btn_chercher_dispo_clicked(GtkWidget *objet, gpointer user_data)
{
    Vol v;
    int id = lire_id_vol(objet);
    if (id <= 0)
        return;
    v = vol_courant(objet, id);
    if (date_valide(v.date) == 0 || calculer_duree(v.hDep, v.hArr) <= 0)
    {
        afficher_message(objet, "Créneau invalide.");
        return;
    }
    calcul_places(objet, 0, 0);
    lister_disponibles(objet, v);
    afficher_message(objet, "Double-cliquez sur un avion puis cliquez sur Affecter.");
}

void on_treeview_dispo_row_activated(GtkTreeView *treeview, GtkTreePath *path,
                                     GtkTreeViewColumn *column, gpointer user_data)
{
    GtkWidget *objet = GTK_WIDGET(treeview);
    avion a;
    Vol v;
    char texte[20];

    if (ligne_cliquee(treeview, path, immat_dispo) == 0)
        return;
    a = chercher("avion.txt", immat_dispo);
    lire_entry(objet, "entry_id_vol", texte, 20);
    v = chercher_vol("vols.txt", atoi(texte));
    if (v.id == -1)
        calcul_places(objet, a.capacite_max, 0);
    else
        calcul_places(objet, a.capacite_max, compter_reservations("reservations.txt", texte));
}

void on_btn_affecter_clicked(GtkWidget *objet, gpointer user_data)
{
    int id, r;
    id = lire_id_vol(objet);
    if (id <= 0)
        return;
    if (strlen(immat_dispo) == 0)
    {
        afficher_message(objet, "Recherchez puis double-cliquez sur un avion.");
        return;
    }
    r = affecter_avion_disponible("vols.txt", "avion.txt", "maintenance.txt", id, immat_dispo);
    if (r == 1)
    {
        lister_disponibles(objet, vol_courant(objet, id));
        actualiser_stats(objet);
        afficher_message(objet, "Avion affecté au vol.");
    }
    else if (r == 0)
        afficher_message(objet, "Vol introuvable dans vols.txt.");
    else if (r == -1)
        afficher_message(objet, "Capacité insuffisante.");
    else if (r == -2)
        afficher_message(objet, "Avion inconnu.");
    else
        afficher_message(objet, "Avion indisponible pour ce vol.");
}

void on_btn_liberer_clicked(GtkWidget *objet, gpointer user_data)
{
    Vol v;
    int id = lire_id_vol(objet);
    if (id <= 0)
        return;
    v = chercher_vol("vols.txt", id);
    if (v.id == -1)
        afficher_message(objet, "Vol introuvable dans vols.txt.");
    else if (strcmp(v.avion, "NONE") == 0)
        afficher_message(objet, "Aucun avion n'est affecté à ce vol.");
    else
    {
        strcpy(v.avion, "NONE");
        if (modifier_vol("vols.txt", id, v) == 1)
        {
            calcul_places(objet, 0, 0);
            actualiser_stats(objet);
            afficher_message(objet, "Avion libéré.");
        }
        else
            afficher_message(objet, "Échec de la libération.");
    }
}

/* ================= Maintenance ================= */

void on_btn_m_enregistrer_clicked(GtkWidget *objet, gpointer user_data)
{
    maintenance m;
    int r;
    lire_entry(objet, "entry_maint_immatriculation", m.immatriculation, 20);
    m.derniere_revision.jour = lire_spin(objet, "spin_revision_jour");
    m.derniere_revision.mois = lire_spin(objet, "spin_revision_mois");
    m.derniere_revision.annee = lire_spin(objet, "spin_revision_annee");
    m.prochaine_echeance.jour = lire_spin(objet, "spin_echeance_jour");
    m.prochaine_echeance.mois = lire_spin(objet, "spin_echeance_mois");
    m.prochaine_echeance.annee = lire_spin(objet, "spin_echeance_annee");
    m.heures_vol = lire_spin(objet, "spin_maint_heures_vol");

    if (chercher("avion.txt", m.immatriculation).capacite_max == -1)
    {
        afficher_message(objet, "Saisissez l'immatriculation d'un avion existant.");
        return;
    }
    if (date_valide(m.derniere_revision) == 0 || date_valide(m.prochaine_echeance) == 0 ||
            date_en_jours(m.prochaine_echeance) <= date_en_jours(m.derniere_revision))
    {
        afficher_message(objet, "Dates invalides.");
        return;
    }
    if (chercher_maintenance("maintenance.txt", m.immatriculation).heures_vol == -1)
        r = ajouter_maintenance("maintenance.txt", m);
    else
        r = modifier_maintenance("maintenance.txt", m.immatriculation, m);
    if (r == 1)
    {
        actualiser_admin(objet);
        afficher_message(objet, "Suivi de maintenance enregistré.");
    }
    else
        afficher_message(objet, "Échec de l'enregistrement.");
}

void on_btn_m_supprimer_clicked(GtkWidget *objet, gpointer user_data)
{
    char immat[20];
    lire_entry(objet, "entry_maint_immatriculation", immat, 20);
    if (chercher_maintenance("maintenance.txt", immat).heures_vol == -1)
    {
        afficher_message(objet, "Aucun suivi pour cet avion.");
        return;
    }
    if (confirmer_suppression())
    {
        supprimer_maintenance("maintenance.txt", immat);
        ecrire_entry(objet, "entry_maint_immatriculation", "");
        actualiser_maint(objet);
        afficher_message(objet, "Suivi supprimé.");
    }
}

void on_btn_m_appliquer_clicked(GtkWidget *objet, gpointer user_data)
{
    char texte[60];
    int n = appliquer_echeances("avion.txt", "maintenance.txt", aujourd_hui());
    actualiser_admin(objet);
    sprintf(texte, "%d avion(s) passé(s) en maintenance.", n);
    afficher_message(objet, texte);
}

void on_treeview_maint_row_activated(GtkTreeView *treeview, GtkTreePath *path,
                                     GtkTreeViewColumn *column, gpointer user_data)
{
    GtkWidget *objet = GTK_WIDGET(treeview);
    char immat[20];
    maintenance m;

    if (ligne_cliquee(treeview, path, immat) == 0)
        return;
    m = chercher_maintenance("maintenance.txt", immat);
    if (m.heures_vol == -1)
        return;
    ecrire_entry(objet, "entry_maint_immatriculation", m.immatriculation);
    ecrire_spin(objet, "spin_maint_heures_vol", m.heures_vol);
    ecrire_spin(objet, "spin_revision_jour", m.derniere_revision.jour);
    ecrire_spin(objet, "spin_revision_mois", m.derniere_revision.mois);
    ecrire_spin(objet, "spin_revision_annee", m.derniere_revision.annee);
    ecrire_spin(objet, "spin_echeance_jour", m.prochaine_echeance.jour);
    ecrire_spin(objet, "spin_echeance_mois", m.prochaine_echeance.mois);
    ecrire_spin(objet, "spin_echeance_annee", m.prochaine_echeance.annee);
}

/* ================= Historique ================= */

int lire_intervention(GtkWidget *objet, intervention *v)
{
    char id[20], type[40];
    lire_entry(objet, "entry_interv_id", id, 20);
    v->id = atoi(id);
    lire_entry(objet, "entry_interv_immatriculation", v->immatriculation, 20);
    v->date.jour = lire_spin(objet, "spin_interv_jour");
    v->date.mois = lire_spin(objet, "spin_interv_mois");
    v->date.annee = lire_spin(objet, "spin_interv_annee");
    lire_combo(objet, "combo_interv_type", type);
    v->type = numero_intervention(type);
    v->duree = lire_spin(objet, "spin_interv_duree");
    v->cout = lire_spin(objet, "spin_interv_cout");

    if (v->id <= 0 || v->type == -1 || v->duree <= 0 || date_valide(v->date) == 0)
    {
        afficher_message(objet, "Vérifiez : identifiant, date, type et durée.");
        return 0;
    }
    if (chercher("avion.txt", v->immatriculation).capacite_max == -1)
    {
        afficher_message(objet, "Saisissez l'immatriculation d'un avion existant.");
        return 0;
    }
    return 1;
}

void vider_intervention(GtkWidget *objet)
{
    ecrire_entry(objet, "entry_interv_id", "");
    ecrire_entry(objet, "entry_interv_immatriculation", "");
    ecrire_spin(objet, "spin_interv_jour", 1);
    ecrire_spin(objet, "spin_interv_mois", 1);
    ecrire_spin(objet, "spin_interv_annee", 2026);
    choisir_combo(objet, "combo_interv_type", 0);
    ecrire_spin(objet, "spin_interv_duree", 1);
    ecrire_spin(objet, "spin_interv_cout", 0);
    id_interv = 0;
}

void on_btn_i_ajouter_clicked(GtkWidget *objet, gpointer user_data)
{
    intervention v;
    if (lire_intervention(objet, &v) == 0)
        return;
    if (ajouter_intervention("interventions.txt", v) == 1)
    {
        vider_intervention(objet);
        actualiser_interv(objet);
        afficher_message(objet, "Intervention ajoutée.");
    }
    else
        afficher_message(objet, "Cet identifiant existe déjà.");
}

void on_btn_i_modifier_clicked(GtkWidget *objet, gpointer user_data)
{
    intervention v;
    int ancien, r;
    if (lire_intervention(objet, &v) == 0)
        return;
    if (id_interv > 0)
        ancien = id_interv;
    else
        ancien = v.id;
    r = modifier_intervention("interventions.txt", ancien, v);
    if (r == 1)
    {
        actualiser_interv(objet);
        afficher_message(objet, "Intervention modifiée.");
    }
    else if (r == -1)
        afficher_message(objet, "Le nouvel identifiant existe déjà.");
    else
        afficher_message(objet, "Intervention introuvable.");
}

void on_btn_i_supprimer_clicked(GtkWidget *objet, gpointer user_data)
{
    char texte[20];
    int id;
    lire_entry(objet, "entry_interv_id", texte, 20);
    if (id_interv > 0)
        id = id_interv;
    else
        id = atoi(texte);
    if (chercher_intervention("interventions.txt", id).id == -1)
    {
        afficher_message(objet, "Double-cliquez sur une intervention ou saisissez son identifiant.");
        return;
    }
    if (confirmer_suppression())
    {
        supprimer_intervention("interventions.txt", id);
        vider_intervention(objet);
        actualiser_interv(objet);
        afficher_message(objet, "Intervention supprimée.");
    }
}

void on_btn_i_vider_clicked(GtkWidget *objet, gpointer user_data)
{
    vider_intervention(objet);
    afficher_message(objet, "");
}

void on_btn_i_filtrer_clicked(GtkWidget *objet, gpointer user_data)
{
    lire_entry(objet, "entry_interv_filtre", filtre_interv, 20);
    actualiser_interv(objet);
}

void on_btn_i_tous_clicked(GtkWidget *objet, gpointer user_data)
{
    strcpy(filtre_interv, "");
    ecrire_entry(objet, "entry_interv_filtre", "");
    actualiser_interv(objet);
}

void on_treeview_interv_row_activated(GtkTreeView *treeview, GtkTreePath *path,
                                      GtkTreeViewColumn *column, gpointer user_data)
{
    GtkWidget *objet = GTK_WIDGET(treeview);
    char texte[20];
    intervention v;

    if (ligne_cliquee(treeview, path, texte) == 0)
        return;
    v = chercher_intervention("interventions.txt", atoi(texte));
    if (v.id == -1)
        return;
    id_interv = v.id;
    ecrire_entry(objet, "entry_interv_id", texte);
    ecrire_entry(objet, "entry_interv_immatriculation", v.immatriculation);
    ecrire_spin(objet, "spin_interv_jour", v.date.jour);
    ecrire_spin(objet, "spin_interv_mois", v.date.mois);
    ecrire_spin(objet, "spin_interv_annee", v.date.annee);
    choisir_combo(objet, "combo_interv_type", v.type);
    ecrire_spin(objet, "spin_interv_duree", v.duree);
    ecrire_spin(objet, "spin_interv_cout", v.cout);
}

/* ================= Personnel navigant ================= */

void on_btn_pn_rechercher_clicked(GtkWidget *objet, gpointer user_data)
{
    actualiser_pn(objet);
}

void on_btn_pn_reinit_clicked(GtkWidget *objet, gpointer user_data)
{
    ecrire_entry(objet, "entry_pn_recherche", "");
    choisir_combo(objet, "combo_pn_critere", 0);
    actualiser_pn(objet);
}

void on_treeview_pn_row_activated(GtkTreeView *treeview, GtkTreePath *path,
                                  GtkTreeViewColumn *column, gpointer user_data)
{
    GtkWidget *objet = GTK_WIDGET(treeview);
    char immat[20], texte[40];
    avion a;
    int reservees;

    if (ligne_cliquee(treeview, path, immat) == 0)
        return;
    a = chercher("avion.txt", immat);
    if (a.capacite_max == -1)
        return;
    remplacer(a.modele, '_', ' ');
    remplacer(a.constructeur, '_', ' ');
    remplacer(a.base, '_', ' ');
    reservees = places_reservees(a.immatriculation);

    ecrire_label(objet, "label_det_immat", a.immatriculation);
    ecrire_label(objet, "label_det_modele", a.modele);
    ecrire_label(objet, "label_det_constructeur", a.constructeur);
    nom_type(a.type, texte);
    ecrire_label(objet, "label_det_type", texte);
    ecrire_label(objet, "label_det_base", a.base);
    sprintf(texte, "%02d/%02d/%d", a.jour, a.mois, a.annee);
    ecrire_label(objet, "label_det_date", texte);
    ecrire_nombre(objet, "label_det_capacite", a.capacite_max);
    ecrire_nombre(objet, "label_det_reservees", reservees);
    ecrire_nombre(objet, "label_det_dispo", places_disponibles(a.capacite_max, reservees));
    nom_etat(a.etat, texte);
    ecrire_label(objet, "label_det_etat", texte);
}

/* ================= Accueil et connexion ================= */

#define FICHIER_USERS "users.txt"   /* une ligne : identifiant;motdepasse;role */

/* retourne 1 si l'identifiant existe ; copie son mot de passe et son role */
int chercher_compte(const char *login, char mdp[], char role[])
{
    char ligne[120], l[40], m[40], r[20];
    int trouve = 0;
    FILE *f = fopen(FICHIER_USERS, "r");

    if (f == NULL)
        return 0;
    while (!trouve && fgets(ligne, sizeof ligne, f) != NULL)
    {
        if (sscanf(ligne, "%39[^;];%39[^;];%19[^;\r\n]", l, m, r) == 3 && strcmp(l, login) == 0)
        {
            strcpy(mdp, m);
            strcpy(role, r);
            trouve = 1;
        }
    }
    fclose(f);
    return trouve;
}

/* message en bas de la carte d'accueil, en clair sur fond sombre */
void message_accueil(GtkWidget *objet, const char *texte)
{
    char *markup = g_markup_printf_escaped("<span foreground=\"#FFC44C\">%s</span>", texte);
    gtk_label_set_markup(GTK_LABEL(lookup_widget(objet, "label_erreur")), markup);
    g_free(markup);
}
void on_btn_connexion_clicked(GtkWidget *objet, gpointer user_data)
{
    GtkWidget *accueil = lookup_widget(objet, "fenetre_accueil");
    GtkWidget *fenetre;
    const char *login, *saisi;
    char mdp[40], role[20];

    login = gtk_entry_get_text(GTK_ENTRY(lookup_widget(objet, "entry_login")));
    saisi = gtk_entry_get_text(GTK_ENTRY(lookup_widget(objet, "entry_mdp")));

    if (strlen(login) == 0 || strlen(saisi) == 0)
    {
        message_accueil(accueil, "Saisissez l'identifiant et le mot de passe.");
        return;
    }
    if (chercher_compte(login, mdp, role) == 0 || strcmp(mdp, saisi) != 0)
    {
        message_accueil(accueil, "Identifiant ou mot de passe incorrect.");
        return;
    }

    if (strcmp(role, "admin") == 0)
    {
        fenetre = create_fenetre_admin();
    }
    else if (strcmp(role, "personnel") == 0)
    {
        fenetre = create_fenetre_avions_pn();
        actualiser_pn(fenetre);
    }
    else
    {
        message_accueil(accueil, "L'espace passager sera ajouté à l'intégration.");
        return;
    }
    gtk_widget_show(fenetre);
    gtk_widget_destroy(accueil);
}

void on_btn_inscription_clicked(GtkWidget *objet, gpointer user_data)
{
    message_accueil(objet, "Contactez l'administrateur pour obtenir un compte.");
}

/* ================= Menu administrateur ================= */

/* place reservee a la gestion d'un camarade */
void ouvrir_module(GtkWidget *menu, const char *titre)
{
    GtkWidget *fenetre = create_fenetre_module();
    char *markup = g_markup_printf_escaped("<span size=\"xx-large\" weight=\"bold\">%s</span>", titre);
    gtk_label_set_markup(GTK_LABEL(lookup_widget(fenetre, "label_module_titre")), markup);
    g_free(markup);
    gtk_widget_show(fenetre);
    gtk_widget_destroy(menu);
}

void on_btn_menu_avions_clicked(GtkWidget *objet, gpointer user_data)
{
    GtkWidget *menu = lookup_widget(objet, "fenetre_admin");
    GtkWidget *fenetre = create_fenetre_avions();
    actualiser_admin(fenetre);
    gtk_widget_show(fenetre);
    gtk_widget_destroy(menu);
}

/* Pour ajouter la gestion d'un camarade : remplacer la ligne ouvrir_module(...)
   par l'ouverture de sa fenetre. */
void on_btn_menu_vols_clicked(GtkWidget *objet, gpointer user_data)
{
    ouvrir_module(lookup_widget(objet, "fenetre_admin"), "Gestion des vols");
}

void on_btn_menu_reservations_clicked(GtkWidget *objet, gpointer user_data)
{
    ouvrir_module(lookup_widget(objet, "fenetre_admin"), "Gestion des réservations");
}

void on_btn_menu_personnel_clicked(GtkWidget *objet, gpointer user_data)
{
    ouvrir_module(lookup_widget(objet, "fenetre_admin"), "Gestion du personnel navigant");
}

void on_btn_menu_aeroports_clicked(GtkWidget *objet, gpointer user_data)
{
    ouvrir_module(lookup_widget(objet, "fenetre_admin"), "Gestion des aéroports");
}

void on_btn_menu_passagers_clicked(GtkWidget *objet, gpointer user_data)
{
    ouvrir_module(lookup_widget(objet, "fenetre_admin"), "Gestion des passagers");
}

void on_btn_admin_deconnexion_clicked(GtkWidget *objet, gpointer user_data)
{
    retour_accueil(lookup_widget(objet, "fenetre_admin"));
}

void on_btn_retour_menu_clicked(GtkWidget *objet, gpointer user_data)
{
    retour_menu(lookup_widget(objet, "fenetre_module"));
}
