#include <gtk/gtk.h>

void on_win_vols_admin_show(GtkWidget *w, gpointer user_data);
void on_b_ajouter_clicked(GtkButton *w, gpointer user_data);
void on_b_modifier_clicked(GtkButton *w, gpointer user_data);
void on_b_supprimer_clicked(GtkButton *w, gpointer user_data);
void on_b_annuler_clicked(GtkButton *w, gpointer user_data);
void on_b_affecter_clicked(GtkButton *w, gpointer user_data);
void on_b_vider_clicked(GtkButton *w, gpointer user_data);
void on_b_rechercher_clicked(GtkButton *w, gpointer user_data);
void on_b_tout_clicked(GtkButton *w, gpointer user_data);
void on_r_tous_toggled(GtkToggleButton *w, gpointer user_data);
void on_r_prog_toggled(GtkToggleButton *w, gpointer user_data);
void on_r_annules_toggled(GtkToggleButton *w, gpointer user_data);
void on_cb_tri_changed(GtkComboBox *w, gpointer user_data);
void on_tv_vols_cursor_changed(GtkTreeView *w, gpointer user_data);
void on_heures_changed(GtkEditable *w, gpointer user_data);
void on_cb_depart_changed(GtkComboBox *w, gpointer user_data);
void on_cb_arrivee_changed(GtkComboBox *w, gpointer user_data);
void on_win_vols_passager_show(GtkWidget *w, gpointer user_data);
void on_bp_rechercher_clicked(GtkButton *w, gpointer user_data);
void on_bp_tous_clicked(GtkButton *w, gpointer user_data);
void on_rp_journee_toggled(GtkToggleButton *w, gpointer user_data);
void on_rp_matin_toggled(GtkToggleButton *w, gpointer user_data);
void on_rp_apm_toggled(GtkToggleButton *w, gpointer user_data);
void on_rp_soir_toggled(GtkToggleButton *w, gpointer user_data);
