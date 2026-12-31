#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <string.h>
#include <time.h>
#include <gtk/gtk.h>
#include "support.h"
#include "callbacks.h"
#include "reservation.h"

static GtkWidget *win;
static char moi[20] = "12345678", sel_vol[20] = "", sel_res[20] = "";

#define W(n) lookup_widget(win, n)
#define TXT(n) gtk_entry_get_text(GTK_ENTRY(W(n)))
#define SET(n, s) gtk_entry_set_text(GTK_ENTRY(W(n)), s)
#define LBL(n, s) gtk_label_set_text(GTK_LABEL(W(n)), s)
#define INT(n) gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(W(n)))
#define SPIN(n, v) gtk_spin_button_set_value(GTK_SPIN_BUTTON(W(n)), v)
#define ON(n) gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(W(n)))
#define CHECK(n, v) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(W(n)), v)
#define IDX(n) gtk_combo_box_get_active(GTK_COMBO_BOX(W(n)))
#define SETIDX(n, i) gtk_combo_box_set_active(GTK_COMBO_BOX(W(n)), i)

static void msg(const char *s)
{
    GtkWidget *d = gtk_message_dialog_new(NULL, GTK_DIALOG_MODAL,
        GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "%s", s);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}
static int confirmer(const char *question)
{
    GtkWidget *d = gtk_message_dialog_new(NULL, GTK_DIALOG_MODAL,
        GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO, "%s", question);
    int reponse = gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
    return reponse == GTK_RESPONSE_YES;
}
static int vol_complet(Reservation r)
{
    Reservation x;
    if (r.statut == 2) return 0;
    if (chercher_res(r.id, &x) && x.statut != 2 && !strcmp(x.vol, r.vol)) return 0;
    return places_libres(r.vol) <= 0;
}
static int vol_parti(Vol v)
{
    struct tm t = {0};
    t.tm_mday = v.d.j; t.tm_mon = v.d.m - 1; t.tm_year = v.d.a - 1900;
    t.tm_hour = v.d.h; t.tm_min = v.d.mn; t.tm_isdst = -1;
    return difftime(mktime(&t), time(NULL)) <= 0;
}
static void nombre(const char *lbl, const char *fmt, double v)
{
    char s[60];
    sprintf(s, fmt, v);
    LBL(lbl, s);
}
static char *combo_txt(const char *n)
{
    return gtk_combo_box_get_active_text(GTK_COMBO_BOX(W(n)));
}

/* ---------- TreeViews : 7 colonnes texte ---------- */
static GtkListStore *preparer(const char *nom, const char **titres)
{
    GtkTreeView *t = GTK_TREE_VIEW(W(nom));
    GtkListStore *s;
    int i;
    if (!gtk_tree_view_get_column(t, 0))
        for (i = 0; i < 7; i++)
            gtk_tree_view_insert_column_with_attributes(t, -1, titres[i],
                gtk_cell_renderer_text_new(), "text", i, NULL);
    s = gtk_list_store_new(7, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    gtk_tree_view_set_model(t, GTK_TREE_MODEL(s));
    g_object_unref(s);
    return s;
}
static void ligne(GtkListStore *s, const char *a, const char *b, const char *c,
                  const char *d, const char *e, const char *f, const char *g)
{
    GtkTreeIter it;
    gtk_list_store_append(s, &it);
    gtk_list_store_set(s, &it, 0, a, 1, b, 2, c, 3, d, 4, e, 5, f, 6, g, -1);
}
static int selection(GtkTreeView *t, char *id)
{
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar *s;
    if (!gtk_tree_selection_get_selected(gtk_tree_view_get_selection(t), &m, &it)) return 0;
    gtk_tree_model_get(m, &it, 0, &s, -1);
    strcpy(id, s);
    g_free(s);
    return 1;
}
static double depart(GtkTreeModel *m, GtkTreeIter *it)
{
    gchar *id;
    Vol v;
    double k = 0;
    gtk_tree_model_get(m, it, 2, &id, -1);
    if (id && chercher_vol(id, &v))
        k = v.d.a * 1e8 + v.d.m * 1e6 + v.d.j * 1e4 + v.d.h * 100 + v.d.mn;
    g_free(id);
    return k;
}
static gint comparer(GtkTreeModel *m, GtkTreeIter *a, GtkTreeIter *b, gpointer p)
{
    double x = depart(m, a), y = depart(m, b);
    return (x > y) - (x < y);
}
static void trier(void)
{
    GtkTreeModel *m = gtk_tree_view_get_model(GTK_TREE_VIEW(W("treeview_reservations")));
    if (!m) return;
    gtk_tree_sortable_set_sort_func(GTK_TREE_SORTABLE(m), 0, comparer, NULL, NULL);
    gtk_tree_sortable_set_sort_column_id(GTK_TREE_SORTABLE(m), 0,
        ON("radio_res_decroissant") ? GTK_SORT_DESCENDING : GTK_SORT_ASCENDING);
}
static void compter(const char *lbl, const char *fmt, GtkListStore *s)
{
    char t[60];
    sprintf(t, fmt, gtk_tree_model_iter_n_children(GTK_TREE_MODEL(s), NULL));
    LBL(lbl, t);
}
/* filtre : 0 tout, 1 recherche, 2 classe/statut/date, 3 mes reservations */
static void afficher_res(const char *tree, int filtre)
{
    const char *t[] = {"N°", "Passager", "Vol", "Classe", "Siège", "Statut", "Prix"};
    GtkListStore *s = preparer(tree, t);
    Reservation r;
    char siege[16], prix[20];
    FILE *f = fopen(F_RES, "r");
    if (!f) return;
    while (lire_res(f, &r)) {
        sprintf(siege, "%d%c", r.rang, 'A' + r.lettre);
        sprintf(prix, "%.2f DT", r.prix);
        if (filtre == 1) {
            const char *champ[] = {r.id, r.passager, r.vol, siege};
            int c = IDX("combo_res_critere");
            if (!strstr(champ[c < 0 ? 0 : c], TXT("entry_res_recherche"))) continue;
        }
        if (filtre == 2) {
            if (IDX("combo_res_f_classe") > 0 && r.classe != IDX("combo_res_f_classe") - 1) continue;
            if (IDX("combo_res_f_statut") > 0 && r.statut != IDX("combo_res_f_statut") - 1) continue;
            if (ON("check_res_f_date") && (r.date.j != INT("spin_res_f_jour")
                || r.date.m != INT("spin_res_f_mois") || r.date.a != INT("spin_res_f_annee"))) continue;
        }
        if (filtre == 3) {
            if (strcmp(r.passager, moi)) continue;
            if (IDX("combo_pas_mes_statut") > 0 && r.statut != IDX("combo_pas_mes_statut") - 1) continue;
        }
        ligne(s, r.id, r.passager, r.vol, CLASSES[r.classe], siege, STATUTS[r.statut], prix);
    }
    fclose(f);
    if (filtre != 3) trier();
    compter(filtre == 3 ? "label_pas_mes_compteur" : "label_res_compteur",
        "%d réservation(s) affichée(s)", s);
    if (filtre == 0) {
        char *vol = combo_txt("combo_res_vol");
        if (vol) nombre("label_res_places", "%.0f", places_libres(vol));
        g_free(vol);
    }
}
static void afficher_vols(int filtre)
{
    const char *t[] = {"Vol", "Départ", "Destination", "Décollage", "Arrivée", "Prix", "Places"};
    GtkListStore *s = preparer("treeview_pas_vols", t);
    Vol v;
    char d[40], a[40], p[20], n[12];
    FILE *f = fopen(F_VOL, "r");
    if (!f) return;
    while (lire_vol(f, &v)) {
        if (v.annule) continue;
        if (filtre && (!strstr(v.dep, TXT("entry_pas_depart"))
            || !strstr(v.dest, TXT("entry_pas_destination")))) continue;
        if (filtre && ON("check_pas_date") && (v.d.j != INT("spin_pas_r_jour")
            || v.d.m != INT("spin_pas_r_mois") || v.d.a != INT("spin_pas_r_annee"))) continue;
        sprintf(d, "%02d/%02d/%d %02d:%02d", v.d.j, v.d.m, v.d.a, v.d.h, v.d.mn);
        sprintf(a, "%02d/%02d/%d %02d:%02d", v.ar.j, v.ar.m, v.ar.a, v.ar.h, v.ar.mn);
        sprintf(p, "%.2f DT", v.prix);
        sprintf(n, "%d", places_libres(v.id));
        ligne(s, v.id, v.dep, v.dest, d, a, p, n);
    }
    fclose(f);
    compter("label_pas_vols_compteur", "%d vol(s) affiché(s)", s);
}
static int date_ok(int j, int m, int a)
{
    int nb[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (a % 4 == 0 && (a % 100 != 0 || a % 400 == 0)) nb[1] = 29;
    return m >= 1 && m <= 12 && j >= 1 && j <= nb[m - 1];
}
static int cin_ok(const char *s)
{
    return strlen(s) == 8 && strspn(s, "0123456789") == 8;
}
/* contrôles communs ; retourne 1 si la réservation est valide */
static int valide(Reservation r)
{
    char autre[20], s[100];
    Vol v;
    if (!*r.id || !*r.passager || strchr(r.id, ' ') || strchr(r.passager, ' '))
        msg("ID obligatoire et sans espaces");
    else if (!cin_ok(r.passager)) msg("CIN : 8 chiffres");
    else if (!date_ok(r.date.j, r.date.m, r.date.a)) msg("Date invalide");
    else if (!chercher_vol(r.vol, &v)) msg("Choisissez un vol");
    else if (r.statut != 2 && vol_parti(v)) msg("Ce vol est déjà parti");
    else if (vol_complet(r)) msg("Vol complet");
    else if (r.statut != 2 && v.annule) msg("Ce vol est annulé");
    else if (r.statut != 2 && v.prix <= 0) msg("Prix non défini pour ce vol (prix.txt)");
    else if (r.lettre < 0) msg("Choisissez un siège");
    else if (r.statut != 2 && siege_occupe(r)) msg("Siège déjà réservé");
    else if (r.statut != 2 && conflit_horaire(r, autre)) {
        sprintf(s, "Conflit horaire avec le vol %s", autre);
        msg(s);
    } else return 1;
    return 0;
}

/* ---------- Administrateur ---------- */
static Reservation saisie_admin(void)
{
    Reservation r = {0};
    char *v = combo_txt("combo_res_vol");
    g_strlcpy(r.id, TXT("entry_res_id"), 20);
    g_strlcpy(r.passager, TXT("entry_res_passager"), 20);
    g_strlcpy(r.vol, v ? v : "", 20);
    g_free(v);
    r.date.j = INT("spin_res_jour"); r.date.m = INT("spin_res_mois"); r.date.a = INT("spin_res_annee");
    r.classe = ON("radio_res_affaires") ? 1 : ON("radio_res_premiere") ? 2 : 0;
    r.statut = ON("radio_res_attente") ? 1 : ON("radio_res_annulee") ? 2 : 0;
    r.rang = INT("spin_res_rang"); r.lettre = IDX("combo_res_lettre");
    r.repas = ON("check_res_repas"); r.pmr = ON("check_res_pmr");
    r.bagages = ON("check_res_bagage") ? INT("spin_res_nb_bagages") : 0;
    r.prix = calculer_prix(r);
    return r;
}
static void prix_admin(void)
{
    nombre("label_res_prix", "%.2f DT", saisie_admin().prix);
}
void on_btn_res_calculer_clicked(GtkButton *button, gpointer user_data) { prix_admin(); }
void on_radio_res_classe_toggled(GtkToggleButton *togglebutton, gpointer user_data) { prix_admin(); }
void on_check_res_service_toggled(GtkToggleButton *togglebutton, gpointer user_data) { prix_admin(); }
void on_spin_res_nb_bagages_value_changed(GtkSpinButton *spinbutton, gpointer user_data) { prix_admin(); }
void on_combo_res_vol_changed(GtkComboBox *combobox, gpointer user_data)
{
    Reservation r = saisie_admin();
    nombre("label_res_places", "%.0f", places_libres(r.vol));
    {
        Vol v;
        char t[200];
        if (chercher_vol(r.vol, &v)) {
            sprintf(t, "Départ : %s  |  Arrivée : %s  |  Date : %02d/%02d/%d  |  Prix de base : %.2f DT",
                v.dep, v.dest, v.d.j, v.d.m, v.d.a, v.prix);
            LBL("label_res_infovol", t);
        } else LBL("label_res_infovol", "-");
    }
    prix_admin();
}
void on_btn_res_ajouter_clicked(GtkButton *button, gpointer user_data)
{
    Reservation r = saisie_admin();
    if (!valide(r)) return;
    msg(ajouter_res(r) ? "Réservation ajoutée" : "Ce numéro existe déjà");
    afficher_res("treeview_reservations", 0);
}
void on_btn_res_modifier_clicked(GtkButton *button, gpointer user_data)
{
    Reservation r = saisie_admin();
    if (!valide(r)) return;
    msg(modifier_res(r) ? "Réservation modifiée" : "Introuvable");
    afficher_res("treeview_reservations", 0);
}
void on_btn_res_supprimer_clicked(GtkButton *button, gpointer user_data)
{
    if (!confirmer("Supprimer cette réservation ?")) return;
    msg(supprimer_res(TXT("entry_res_id")) ? "Supprimée" : "Introuvable");
    afficher_res("treeview_reservations", 0);
}
void on_btn_res_vider_clicked(GtkButton *button, gpointer user_data)
{
    SET("entry_res_id", ""); SET("entry_res_passager", "");
    SETIDX("combo_res_vol", -1); SETIDX("combo_res_lettre", -1);
    CHECK("check_res_repas", FALSE); CHECK("check_res_pmr", FALSE); CHECK("check_res_bagage", FALSE);
}
void on_treeview_reservations_cursor_changed(GtkTreeView *t, gpointer user_data)
{
    char id[20];
    Reservation r;
    Vol v;
    FILE *f;
    int i = 0;
    if (!selection(t, id) || !chercher_res(id, &r)) return;
    SET("entry_res_id", r.id); SET("entry_res_passager", r.passager);
    SPIN("spin_res_jour", r.date.j); SPIN("spin_res_mois", r.date.m); SPIN("spin_res_annee", r.date.a);
    if ((f = fopen(F_VOL, "r"))) {
        for (; lire_vol(f, &v); i++)
            if (!strcmp(v.id, r.vol)) SETIDX("combo_res_vol", i);
        fclose(f);
    }
    CHECK(r.classe == 1 ? "radio_res_affaires" : r.classe == 2 ? "radio_res_premiere" : "radio_res_eco", TRUE);
    CHECK(r.statut == 1 ? "radio_res_attente" : r.statut == 2 ? "radio_res_annulee" : "radio_res_confirmee", TRUE);
    SPIN("spin_res_rang", r.rang); SETIDX("combo_res_lettre", r.lettre);
    CHECK("check_res_repas", r.repas); CHECK("check_res_pmr", r.pmr);
    CHECK("check_res_bagage", r.bagages > 0);
    if (r.bagages) SPIN("spin_res_nb_bagages", r.bagages);
    prix_admin();
}
void on_treeview_reservations_row_activated(GtkTreeView *treeview, GtkTreePath *path, GtkTreeViewColumn *column, gpointer user_data) {}
void on_btn_res_rechercher_clicked(GtkButton *button, gpointer user_data) { afficher_res("treeview_reservations", 1); }
void on_btn_res_filtrer_clicked(GtkButton *button, gpointer user_data) { afficher_res("treeview_reservations", 2); }
void on_btn_res_reinitialiser_clicked(GtkButton *button, gpointer user_data) { afficher_res("treeview_reservations", 0); }
void on_combo_res_f_classe_changed(GtkComboBox *combobox, gpointer user_data) { afficher_res("treeview_reservations", 2); }
void on_combo_res_f_statut_changed(GtkComboBox *combobox, gpointer user_data) { afficher_res("treeview_reservations", 2); }
void on_check_res_f_date_toggled(GtkToggleButton *togglebutton, gpointer user_data) { afficher_res("treeview_reservations", 2); }
void on_radio_res_croissant_toggled(GtkToggleButton *togglebutton, gpointer user_data) { trier(); }
void on_radio_res_decroissant_toggled(GtkToggleButton *togglebutton, gpointer user_data) { trier(); }

/* ---------- Passager ---------- */
static Reservation saisie_passager(void)
{
    Reservation r = {0};
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    int n = 1;
    Reservation x;
    do sprintf(r.id, "R%03d", n++); while (chercher_res(r.id, &x));
    strcpy(r.passager, moi);
    strcpy(r.vol, sel_vol);
    r.date.j = t->tm_mday; r.date.m = t->tm_mon + 1; r.date.a = t->tm_year + 1900;
    r.classe = ON("radio_pas_affaires") ? 1 : ON("radio_pas_premiere") ? 2 : 0;
    r.rang = INT("spin_pas_rang"); r.lettre = IDX("combo_pas_lettre");
    r.repas = ON("check_pas_repas"); r.pmr = ON("check_pas_pmr");
    r.bagages = ON("check_pas_bagage") ? INT("spin_pas_nb_bagages") : 0;
    r.prix = calculer_prix(r);
    return r;
}
static void prix_passager(void)
{
    Reservation r = saisie_passager();
    Vol v;
    float services = 20 * r.repas + 15 * r.pmr + 40 * r.bagages;
    if (!chercher_vol(r.vol, &v)) return;
    nombre("label_pas_base", "%.2f DT", v.prix);
    nombre("label_pas_supclasse", "%.2f DT", r.prix - v.prix - services);
    nombre("label_pas_services_prix", "%.2f DT", services);
    nombre("label_pas_remise", "%.2f DT", 0);
    nombre("label_pas_total", "%.2f DT", r.prix);
}
void on_btn_pas_calculer_clicked(GtkButton *button, gpointer user_data) { prix_passager(); }
void on_radio_pas_classe_toggled(GtkToggleButton *togglebutton, gpointer user_data) { prix_passager(); }
void on_check_pas_service_toggled(GtkToggleButton *togglebutton, gpointer user_data) { prix_passager(); }
void on_spin_pas_nb_bagages_value_changed(GtkSpinButton *spinbutton, gpointer user_data) { prix_passager(); }
void on_check_pas_date_toggled(GtkToggleButton *togglebutton, gpointer user_data) {}
void on_btn_pas_rechercher_clicked(GtkButton *button, gpointer user_data) { afficher_vols(1); }
void on_btn_pas_tous_clicked(GtkButton *button, gpointer user_data) { afficher_vols(0); }
void on_treeview_pas_vols_cursor_changed(GtkTreeView *t, gpointer user_data)
{
    if (!selection(t, sel_vol)) return;
    LBL("label_pas_volsel", sel_vol);
    nombre("label_pas_places", "%.0f", places_libres(sel_vol));
    prix_passager();
}
static void actualiser(void)
{
    Reservation r;
    FILE *f = fopen(F_RES, "r");
    GtkComboBox *c = GTK_COMBO_BOX(W("combo_pas_a_reservation"));
    afficher_res("treeview_pas_mes_res", 3);
    gtk_list_store_clear(GTK_LIST_STORE(gtk_combo_box_get_model(c)));
    if (!f) return;
    while (lire_res(f, &r))
        if (!strcmp(r.passager, moi) && r.statut != 2) gtk_combo_box_append_text(c, r.id);
    fclose(f);
}
void on_btn_pas_confirmer_clicked(GtkButton *button, gpointer user_data)
{
    Reservation r = saisie_passager();
    if (!valide(r)) return;
    if (places_libres(r.vol) <= 0) { msg("Vol complet"); return; }
    if (ajouter_res(r)) msg("Réservation confirmée");
    actualiser();
    afficher_vols(0);
}
void on_btn_pas_vider_clicked(GtkButton *button, gpointer user_data)
{
    sel_vol[0] = '\0';
    LBL("label_pas_volsel", "-");
    SETIDX("combo_pas_lettre", -1);
}
void on_btn_pas_mes_actualiser_clicked(GtkButton *button, gpointer user_data) { actualiser(); }
void on_combo_pas_mes_statut_changed(GtkComboBox *combobox, gpointer user_data) { afficher_res("treeview_pas_mes_res", 3); }
void on_treeview_pas_mes_res_cursor_changed(GtkTreeView *t, gpointer user_data)
{
    Reservation r;
    Vol v;
    char s[100];
    if (!selection(t, sel_res) || !chercher_res(sel_res, &r) || !chercher_vol(r.vol, &v)) return;
    LBL("label_pas_d_id", r.id); LBL("label_pas_d_vol", r.vol);
    sprintf(s, "%s - %s", v.dep, v.dest); LBL("label_pas_d_trajet", s);
    sprintf(s, "%02d/%02d/%d %02d:%02d", v.d.j, v.d.m, v.d.a, v.d.h, v.d.mn); LBL("label_pas_d_depart", s);
    sprintf(s, "%02d/%02d/%d %02d:%02d", v.ar.j, v.ar.m, v.ar.a, v.ar.h, v.ar.mn); LBL("label_pas_d_arrivee", s);
    LBL("label_pas_d_classe", CLASSES[r.classe]);
    sprintf(s, "%d%c", r.rang, 'A' + r.lettre); LBL("label_pas_d_siege", s);
    sprintf(s, "Repas:%d PMR:%d Bagages:%d", r.repas, r.pmr, r.bagages); LBL("label_pas_d_services", s);
    nombre("label_pas_d_prix", "%.2f DT", r.prix);
    LBL("label_pas_d_statut", STATUTS[r.statut]);
    SPIN("spin_pas_m_rang", r.rang); SETIDX("combo_pas_m_lettre", r.lettre);
    CHECK("check_pas_m_repas", r.repas); CHECK("check_pas_m_pmr", r.pmr);
    CHECK("check_pas_m_bagage", r.bagages > 0);
    if (r.bagages) SPIN("spin_pas_m_nb_bagages", r.bagages);
}
void on_btn_pas_m_enregistrer_clicked(GtkButton *button, gpointer user_data)
{
    Reservation r;
    if (!chercher_res(sel_res, &r) || strcmp(r.passager, moi) || r.statut == 2) {
        msg("Sélectionnez une réservation active");
        return;
    }
    r.rang = INT("spin_pas_m_rang"); r.lettre = IDX("combo_pas_m_lettre");
    r.repas = ON("check_pas_m_repas"); r.pmr = ON("check_pas_m_pmr");
    r.bagages = ON("check_pas_m_bagage") ? INT("spin_pas_m_nb_bagages") : 0;
    r.prix = calculer_prix(r);
    if (!valide(r)) return;
    if (modifier_res(r)) msg("Modification enregistrée");
    actualiser();
}
void on_check_pas_m_service_toggled(GtkToggleButton *togglebutton, gpointer user_data) {}
void on_spin_pas_m_nb_bagages_value_changed(GtkSpinButton *spinbutton, gpointer user_data) {}
static int res_a_annuler(Reservation *r)
{
    char *id = combo_txt("combo_pas_a_reservation");
    int ok = id && chercher_res(id, r);
    g_free(id);
    return ok;
}
void on_btn_pas_a_calculer_clicked(GtkButton *button, gpointer user_data)
{
    Reservation r;
    float m;
    if (!res_a_annuler(&r)) return;
    m = remboursement(r);
    LBL("label_pas_a_vol", r.vol);
    {
        Vol v;
        struct tm t = {0};
        char d[40];
        if (chercher_vol(r.vol, &v)) {
            sprintf(d, "%02d/%02d/%d %02d:%02d", v.d.j, v.d.m, v.d.a, v.d.h, v.d.mn);
            LBL("label_pas_a_depart", d);
            t.tm_mday = v.d.j; t.tm_mon = v.d.m - 1; t.tm_year = v.d.a - 1900;
            t.tm_hour = v.d.h; t.tm_min = v.d.mn; t.tm_isdst = -1;
            nombre("label_pas_a_delai", "%.0f h", difftime(mktime(&t), time(NULL)) / 3600);
        }
    }
    nombre("label_pas_a_paye", "%.2f DT", r.prix);
    nombre("label_pas_a_taux", "%.0f %%", r.prix > 0 ? 100 * m / r.prix : 0);
    nombre("label_pas_a_rembourse", "%.2f DT", m);
}
void on_combo_pas_a_reservation_changed(GtkComboBox *combobox, gpointer user_data) { on_btn_pas_a_calculer_clicked(NULL, NULL); }
void on_btn_pas_a_confirmer_clicked(GtkButton *button, gpointer user_data)
{
    Reservation r;
    char s[80];
    if (!res_a_annuler(&r)) { msg("Choisissez une réservation"); return; }
    {
        Vol v;
        if (chercher_vol(r.vol, &v) && vol_parti(v)) {
            msg("Vol déjà parti : annulation impossible");
            return;
        }
    }
    if (!confirmer("Annuler cette réservation ?")) return;
    sprintf(s, "Réservation annulée. Remboursement : %.2f DT", remboursement(r));
    r.statut = 2;
    if (modifier_res(r)) msg(s);
    actualiser();
    afficher_vols(0);
}

/* ---------- Général ---------- */
void on_btn_deconnexion_clicked(GtkButton *button, gpointer user_data) { gtk_main_quit(); }
void on_fenetre_reservations_destroy(GtkObject *object, gpointer user_data) { gtk_main_quit(); }
void on_fenetre_reservations_passager_destroy(GtkObject *object, gpointer user_data) { gtk_main_quit(); }
void on_btn_conflit_ok_clicked(GtkButton *button, gpointer user_data) { gtk_widget_hide(gtk_widget_get_toplevel(GTK_WIDGET(button))); }

/* appelée par main.c après la création de la fenêtre */
void initialiser(GtkWidget *w, int passager, const char *cin)
{
    Vol v;
    FILE *f;
    win = w;
    if (cin) g_strlcpy(moi, cin, 20);
    if (passager) {
        afficher_vols(0);
        actualiser();
    } else {
        if ((f = fopen(F_VOL, "r"))) {
            while (lire_vol(f, &v))
                gtk_combo_box_append_text(GTK_COMBO_BOX(W("combo_res_vol")), v.id);
            fclose(f);
        }
        afficher_res("treeview_reservations", 0);
    }
}
