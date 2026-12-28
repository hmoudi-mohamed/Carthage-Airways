#include <gtk/gtk.h>

void actualiser_admin(GtkWidget *objet);
void actualiser_pn(GtkWidget *objet);
gboolean on_fenetre_delete_event(GtkWidget *objet, GdkEvent *event, gpointer user_data);

void on_btn_deconnexion_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_pn_deconnexion_clicked(GtkWidget *objet, gpointer user_data);

/* Onglet Avions */
void on_btn_ajouter_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_modifier_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_supprimer_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_vider_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_rechercher_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_reinitialiser_clicked(GtkWidget *objet, gpointer user_data);
void on_spin_capacite_value_changed(GtkWidget *objet, gpointer user_data);
void on_radio_croissant_toggled(GtkWidget *objet, gpointer user_data);
void on_radio_decroissant_toggled(GtkWidget *objet, gpointer user_data);
void on_combo_filtre_type_changed(GtkWidget *objet, gpointer user_data);
void on_combo_filtre_etat_changed(GtkWidget *objet, gpointer user_data);
void on_check_maintenance_toggled(GtkWidget *objet, gpointer user_data);
void on_treeview_avions_row_activated(GtkTreeView *treeview, GtkTreePath *path,
                                      GtkTreeViewColumn *column, gpointer user_data);

/* Statistiques */
void on_btn_actualiser_stats_clicked(GtkWidget *objet, gpointer user_data);

/* Disponibilite */
void on_btn_chercher_dispo_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_affecter_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_liberer_clicked(GtkWidget *objet, gpointer user_data);
void on_treeview_dispo_row_activated(GtkTreeView *treeview, GtkTreePath *path,
                                     GtkTreeViewColumn *column, gpointer user_data);

/* Maintenance */
void on_btn_m_enregistrer_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_m_supprimer_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_m_appliquer_clicked(GtkWidget *objet, gpointer user_data);
void on_treeview_maint_row_activated(GtkTreeView *treeview, GtkTreePath *path,
                                     GtkTreeViewColumn *column, gpointer user_data);

/* Historique */
void on_btn_i_ajouter_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_i_modifier_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_i_supprimer_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_i_vider_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_i_filtrer_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_i_tous_clicked(GtkWidget *objet, gpointer user_data);
void on_treeview_interv_row_activated(GtkTreeView *treeview, GtkTreePath *path,
                                     GtkTreeViewColumn *column, gpointer user_data);

/* Personnel navigant */
void on_btn_pn_rechercher_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_pn_reinit_clicked(GtkWidget *objet, gpointer user_data);
void on_treeview_pn_row_activated(GtkTreeView *treeview, GtkTreePath *path,
                                     GtkTreeViewColumn *column, gpointer user_data);

/* Accueil et connexion */
void on_btn_connexion_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_inscription_clicked(GtkWidget *objet, gpointer user_data);

/* Menu administrateur */
void on_btn_menu_avions_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_menu_vols_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_menu_reservations_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_menu_personnel_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_menu_aeroports_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_menu_passagers_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_admin_deconnexion_clicked(GtkWidget *objet, gpointer user_data);
void on_btn_retour_menu_clicked(GtkWidget *objet, gpointer user_data);
