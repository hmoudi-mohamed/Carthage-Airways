/* callbacks.c : LIAISON entre l'interface Glade 2 et le backend vol.c */
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gtk/gtk.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "vol.h"

/* Retrouve un widget par son nom Glade, à partir de n'importe quel widget w. */
#define W(nom)  lookup_widget(GTK_WIDGET(w), nom)

/* ---------- petits outils ---------- */

static const char *lire(gpointer w, const char *nom)
{
    return gtk_entry_get_text(GTK_ENTRY(W(nom)));
}

static void ecrire(gpointer w, const char *nom, const char *texte)
{
    gtk_entry_set_text(GTK_ENTRY(W(nom)), texte);
}

static GtkEntry *entree_combo(gpointer w, const char *nom)
{
    return GTK_ENTRY(gtk_bin_get_child(GTK_BIN(W(nom))));
}

static const char *lire_combo(gpointer w, const char *nom)
{
    return gtk_entry_get_text(entree_combo(w, nom));
}

/* Texte doré dans un label. */
static void dorer(gpointer w, const char *nom, const char *texte)
{
    char *m = g_markup_printf_escaped("<span foreground=\"#f5b82e\" weight=\"bold\">%s</span>", texte);
    gtk_label_set_markup(GTK_LABEL(W(nom)), m);
    g_free(m);
}

/* Copie un champ sans les espaces au début et à la fin. */
static void copier(char *dest, size_t taille, const char *source)
{
    char *s = g_strstrip(g_strdup(source));
    snprintf(dest, taille, "%s", s);
    g_free(s);
}

static void texte_duree(char *s, size_t taille, const Vol *v)
{
    int d = vol_duree(v->h_dep, v->h_arr);
    if (d < 0)
        snprintf(s, taille, "-");
    else
        snprintf(s, taille, "%dh%02d", d / 60, d % 60);
}

/* ---------- tableaux ---------- */

enum { C_ID, C_DEP, C_ARR, C_DATE, C_HDEP, C_HARR, C_DUREE, C_AVION, C_PASS, C_STATUT, NB_COL };

static void creer_colonnes(GtkTreeView *tv, int admin)
{
    const char *titres[NB_COL] = {"Vol", "Départ", "Arrivée", "Date", "H. départ",
                                  "H. arrivée", "Durée", "Avion", "Passagers", "Statut"};
    GtkListStore *liste;
    int i;

    liste = gtk_list_store_new(NB_COL, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    gtk_tree_view_set_model(tv, GTK_TREE_MODEL(liste));
    g_object_unref(liste);

    for (i = 0; i < NB_COL; i++) {
        GtkTreeViewColumn *col;
        if (!admin && (i == C_AVION || i == C_PASS))
            continue;                   /* informations réservées à l'admin */
        col = gtk_tree_view_column_new_with_attributes(titres[i],
                  gtk_cell_renderer_text_new(), "text", i, NULL);
        gtk_tree_view_column_set_expand(col, TRUE);
        gtk_tree_view_append_column(tv, col);
    }
}

static int afficher(GtkTreeView *tv, const Filtre *f, int tri)
{
    static Vol t[VOL_MAX];
    GtkListStore *liste = GTK_LIST_STORE(gtk_tree_view_get_model(tv));
    int i, n, trouves = 0;

    n = vol_charger(t, VOL_MAX);
    vol_trier(t, n, tri);
    gtk_list_store_clear(liste);
    for (i = 0; i < n; i++) {
        GtkTreeIter it;
        char depart[64], arrivee[64], duree[16], pass[16];

        if (!vol_correspond(&t[i], f))
            continue;
        snprintf(depart, sizeof depart, "%s (%s)", t[i].ville_dep, t[i].iata_dep);
        snprintf(arrivee, sizeof arrivee, "%s (%s)", t[i].ville_arr, t[i].iata_arr);
        texte_duree(duree, sizeof duree, &t[i]);
        snprintf(pass, sizeof pass, "%d", t[i].passagers);
        gtk_list_store_append(liste, &it);
        gtk_list_store_set(liste, &it, C_ID, t[i].id, C_DEP, depart, C_ARR, arrivee,
            C_DATE, t[i].date, C_HDEP, t[i].h_dep, C_HARR, t[i].h_arr, C_DUREE, duree,
            C_AVION, t[i].avion[0] ? t[i].avion : "-", C_PASS, pass,
            C_STATUT, t[i].annule ? "Annulé" : "Programmé", -1);
        trouves++;
    }
    return trouves;
}

static int actif(gpointer w, const char *nom)
{
    return gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(W(nom)));
}

static void message(gpointer w, GtkMessageType type, const char *texte)
{
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(gtk_widget_get_toplevel(GTK_WIDGET(w))),
                       GTK_DIALOG_MODAL, type, GTK_BUTTONS_OK, "%s", texte);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

static int confirmer(gpointer w, const char *texte)
{
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(gtk_widget_get_toplevel(GTK_WIDGET(w))),
                       GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO, "%s", texte);
    int oui = gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_YES;
    gtk_widget_destroy(d);
    return oui;
}

/* ---------- espace administrateur ---------- */

static int actualiser_admin(gpointer w)
{
    Filtre f = {{0}};
    GtkTreeView *tv = GTK_TREE_VIEW(W("tv_vols"));

    if (!gtk_tree_view_get_model(tv))       /* fenêtre pas encore prête */
        return 0;
    copier(f.id, sizeof f.id, lire(w, "e_rech_id"));
    copier(f.ville_dep, sizeof f.ville_dep, lire_combo(w, "cb_f_depart"));
    copier(f.ville_arr, sizeof f.ville_arr, lire_combo(w, "cb_f_arrivee"));
    copier(f.date, sizeof f.date, lire(w, "e_f_date"));
    f.statut = actif(w, "r_prog") ? 1 : actif(w, "r_annules") ? 2 : 0;
    return afficher(tv, &f, gtk_combo_box_get_active(GTK_COMBO_BOX(W("cb_tri"))));
}

static int lire_formulaire(gpointer w, Vol *v)
{
    char pass[16], *fin;

    memset(v, 0, sizeof *v);
    copier(v->id, sizeof v->id, lire(w, "e_id"));
    copier(v->ville_dep, sizeof v->ville_dep, lire_combo(w, "cb_depart"));
    copier(v->ville_arr, sizeof v->ville_arr, lire_combo(w, "cb_arrivee"));
    copier(v->iata_dep, sizeof v->iata_dep, lire(w, "e_iata_dep"));
    copier(v->iata_arr, sizeof v->iata_arr, lire(w, "e_iata_arr"));
    copier(v->date, sizeof v->date, lire(w, "e_date"));
    copier(v->avion, sizeof v->avion, lire(w, "e_avion"));
    copier(v->h_dep, sizeof v->h_dep, lire(w, "e_hdep"));
    copier(v->h_arr, sizeof v->h_arr, lire(w, "e_harr"));
    copier(pass, sizeof pass, lire(w, "e_passagers"));
    v->passagers = (int)strtol(pass, &fin, 10);
    return pass[0] && !*fin && v->passagers >= 0;
}

static void montrer_statut(gpointer w, const char *id)
{
    static Vol t[VOL_MAX];
    int n = vol_charger(t, VOL_MAX), i = vol_index(t, n, id);

    dorer(w, "l_statut", i < 0 ? "-" : t[i].annule ? "Annulé" : "Programmé");
}

static void vider(gpointer w)
{
    const char *champs[] = {"e_id", "e_passagers", "e_iata_dep", "e_iata_arr",
                            "e_date", "e_avion", "e_hdep", "e_harr"};
    int i;

    for (i = 0; i < 8; i++)
        ecrire(w, champs[i], "");
    gtk_entry_set_text(entree_combo(w, "cb_depart"), "");
    gtk_entry_set_text(entree_combo(w, "cb_arrivee"), "");
    dorer(w, "l_statut", "-");
    gtk_tree_selection_unselect_all(
        gtk_tree_view_get_selection(GTK_TREE_VIEW(W("tv_vols"))));
}

/* Affiche le résultat d'une opération du backend. */
static void terminer(gpointer w, const char *erreur, const char *succes, const char *id)
{
    if (erreur) {
        message(w, GTK_MESSAGE_ERROR, erreur);
        return;
    }
    actualiser_admin(w);
    montrer_statut(w, id);
    message(w, GTK_MESSAGE_INFO, succes);
}

void on_win_vols_admin_show(GtkWidget *w, gpointer user_data)
{
    GtkTreeView *tv = GTK_TREE_VIEW(W("tv_vols"));

    if (!gtk_tree_view_get_model(tv)) {
        creer_colonnes(tv, 1);
        gtk_combo_box_set_active(GTK_COMBO_BOX(W("cb_tri")), 0);
    }
    actualiser_admin(w);
}

void on_b_ajouter_clicked(GtkButton *w, gpointer user_data)
{
    Vol v;
    if (!lire_formulaire(w, &v))
        terminer(w, "Passagers prévus : saisissez un nombre.", NULL, "");
    else
        terminer(w, vol_ajouter(&v), "Vol ajouté.", v.id);
}

void on_b_modifier_clicked(GtkButton *w, gpointer user_data)
{
    Vol v;
    if (!lire_formulaire(w, &v))
        terminer(w, "Passagers prévus : saisissez un nombre.", NULL, "");
    else
        terminer(w, vol_modifier(&v), "Vol modifié.", v.id);
}

void on_b_supprimer_clicked(GtkButton *w, gpointer user_data)
{
    char id[20];
    const char *err;

    copier(id, sizeof id, lire(w, "e_id"));
    if (!id[0]) {
        terminer(w, "Sélectionnez un vol dans le tableau.", NULL, "");
        return;
    }
    if (!confirmer(w, "Supprimer définitivement ce vol ?"))
        return;
    err = vol_supprimer(id);
    if (!err)
        vider(w);
    terminer(w, err, "Vol supprimé.", id);
}

void on_b_annuler_clicked(GtkButton *w, gpointer user_data)
{
    char id[20];

    copier(id, sizeof id, lire(w, "e_id"));
    if (!id[0])
        terminer(w, "Sélectionnez un vol dans le tableau.", NULL, "");
    else if (confirmer(w, "Annuler ce vol ?"))
        terminer(w, vol_annuler(id), "Vol annulé.", id);
}

void on_b_affecter_clicked(GtkButton *w, gpointer user_data)
{
    char id[20], avion[20];

    copier(id, sizeof id, lire(w, "e_id"));
    copier(avion, sizeof avion, lire(w, "e_avion"));
    terminer(w, vol_affecter(id, avion), "Avion affecté au vol.", id);
}

void on_b_vider_clicked(GtkButton *w, gpointer user_data)
{
    vider(w);
}

void on_b_rechercher_clicked(GtkButton *w, gpointer user_data)
{
    if (actualiser_admin(w) == 0)
        message(w, GTK_MESSAGE_INFO, "Aucun vol trouvé.");
}

void on_b_tout_clicked(GtkButton *w, gpointer user_data)
{
    ecrire(w, "e_rech_id", "");
    ecrire(w, "e_f_date", "");
    gtk_entry_set_text(entree_combo(w, "cb_f_depart"), "");
    gtk_entry_set_text(entree_combo(w, "cb_f_arrivee"), "");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(W("r_tous")), TRUE);
    actualiser_admin(w);
}

void on_r_tous_toggled(GtkToggleButton *w, gpointer user_data)    { actualiser_admin(w); }
void on_r_prog_toggled(GtkToggleButton *w, gpointer user_data)    { actualiser_admin(w); }
void on_r_annules_toggled(GtkToggleButton *w, gpointer user_data) { actualiser_admin(w); }
void on_cb_tri_changed(GtkComboBox *w, gpointer user_data)        { actualiser_admin(w); }

/* Clic sur une ligne : le formulaire se remplit. */
void on_tv_vols_cursor_changed(GtkTreeView *w, gpointer user_data)
{
    static Vol t[VOL_MAX];
    GtkTreeModel *m;
    GtkTreeIter it;
    char *id, pass[16];
    int n, i;

    if (!gtk_tree_selection_get_selected(gtk_tree_view_get_selection(w), &m, &it))
        return;
    gtk_tree_model_get(m, &it, C_ID, &id, -1);
    n = vol_charger(t, VOL_MAX);
    i = vol_index(t, n, id);
    g_free(id);
    if (i < 0)
        return;
    ecrire(w, "e_id", t[i].id);
    snprintf(pass, sizeof pass, "%d", t[i].passagers);
    ecrire(w, "e_passagers", pass);
    gtk_entry_set_text(entree_combo(w, "cb_depart"), t[i].ville_dep);
    gtk_entry_set_text(entree_combo(w, "cb_arrivee"), t[i].ville_arr);
    ecrire(w, "e_iata_dep", t[i].iata_dep);
    ecrire(w, "e_iata_arr", t[i].iata_arr);
    ecrire(w, "e_date", t[i].date);
    ecrire(w, "e_avion", t[i].avion);
    ecrire(w, "e_hdep", t[i].h_dep);
    ecrire(w, "e_harr", t[i].h_arr);
    dorer(w, "l_statut", t[i].annule ? "Annulé" : "Programmé");
}

/* La durée se calcule pendant la saisie des heures. */
void on_heures_changed(GtkEditable *w, gpointer user_data)
{
    Vol v = {{0}};
    char s[16];

    copier(v.h_dep, sizeof v.h_dep, lire(w, "e_hdep"));
    copier(v.h_arr, sizeof v.h_arr, lire(w, "e_harr"));
    texte_duree(s, sizeof s, &v);
    dorer(w, "l_duree", s);
}

/* Choisir une ville remplit le code IATA. */
static void iata(gpointer w, const char *combo, const char *champ)
{
    static const char *villes[][2] = {
        {"Tunis", "TUN"}, {"Djerba", "DJE"}, {"Monastir", "MIR"}, {"Sfax", "SFA"},
        {"Tozeur", "TOE"}, {"Paris", "CDG"}, {"Rome", "FCO"}, {"Istanbul", "IST"},
        {"Le Caire", "CAI"}, {"Dubai", "DXB"}
    };
    int i;

    for (i = 0; i < 10; i++)
        if (!strcmp(lire_combo(w, combo), villes[i][0]))
            ecrire(w, champ, villes[i][1]);
}

void on_cb_depart_changed(GtkComboBox *w, gpointer user_data)  { iata(w, "cb_depart", "e_iata_dep"); }
void on_cb_arrivee_changed(GtkComboBox *w, gpointer user_data) { iata(w, "cb_arrivee", "e_iata_arr"); }

/* ---------- espace passager ---------- */

static int actualiser_passager(gpointer w)
{
    Filtre f = {{0}};
    GtkTreeView *tv = GTK_TREE_VIEW(W("tvp_vols"));

    if (!gtk_tree_view_get_model(tv))
        return 0;
    copier(f.ville_dep, sizeof f.ville_dep, lire_combo(w, "cbp_depart"));
    copier(f.ville_arr, sizeof f.ville_arr, lire_combo(w, "cbp_arrivee"));
    copier(f.date, sizeof f.date, lire(w, "ep_date"));
    f.statut = 1;
    f.periode = actif(w, "rp_matin") ? 1 : actif(w, "rp_apm") ? 2 : actif(w, "rp_soir") ? 3 : 0;
    return afficher(tv, &f, 0);
}

void on_win_vols_passager_show(GtkWidget *w, gpointer user_data)
{
    GtkTreeView *tv = GTK_TREE_VIEW(W("tvp_vols"));

    if (!gtk_tree_view_get_model(tv))
        creer_colonnes(tv, 0);
    actualiser_passager(w);
}

void on_bp_rechercher_clicked(GtkButton *w, gpointer user_data)
{
    if (actualiser_passager(w) == 0)
        message(w, GTK_MESSAGE_INFO, "Aucun vol trouvé.");
}

void on_bp_tous_clicked(GtkButton *w, gpointer user_data)
{
    gtk_entry_set_text(entree_combo(w, "cbp_depart"), "");
    gtk_entry_set_text(entree_combo(w, "cbp_arrivee"), "");
    ecrire(w, "ep_date", "");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(W("rp_journee")), TRUE);
    actualiser_passager(w);
}

void on_rp_journee_toggled(GtkToggleButton *w, gpointer user_data) { actualiser_passager(w); }
void on_rp_matin_toggled(GtkToggleButton *w, gpointer user_data)   { actualiser_passager(w); }
void on_rp_apm_toggled(GtkToggleButton *w, gpointer user_data)     { actualiser_passager(w); }
void on_rp_soir_toggled(GtkToggleButton *w, gpointer user_data)    { actualiser_passager(w); }
