#include <gtk/gtk.h>


void
on_fenetre_reservations_destroy        (GtkObject       *object,
                                        gpointer         user_data);

void
on_btn_deconnexion_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
on_combo_res_vol_changed               (GtkComboBox     *combobox,
                                        gpointer         user_data);

void
on_radio_res_classe_toggled            (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_check_res_service_toggled           (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_spin_res_nb_bagages_value_changed   (GtkSpinButton   *spinbutton,
                                        gpointer         user_data);

void
on_btn_res_calculer_clicked            (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_res_ajouter_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_res_modifier_clicked            (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_res_supprimer_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_res_vider_clicked               (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_res_rechercher_clicked          (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_res_reinitialiser_clicked       (GtkButton       *button,
                                        gpointer         user_data);

void
on_combo_res_f_classe_changed          (GtkComboBox     *combobox,
                                        gpointer         user_data);

void
on_combo_res_f_statut_changed          (GtkComboBox     *combobox,
                                        gpointer         user_data);

void
on_check_res_f_date_toggled            (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_btn_res_filtrer_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
on_radio_res_croissant_toggled         (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_radio_res_decroissant_toggled       (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_treeview_reservations_row_activated (GtkTreeView     *treeview,
                                        GtkTreePath     *path,
                                        GtkTreeViewColumn *column,
                                        gpointer         user_data);

void
on_treeview_reservations_cursor_changed
                                        (GtkTreeView     *treeview,
                                        gpointer         user_data);

void
on_fenetre_reservations_passager_destroy
                                        (GtkObject       *object,
                                        gpointer         user_data);

void
on_check_pas_date_toggled              (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_btn_pas_rechercher_clicked          (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_pas_tous_clicked                (GtkButton       *button,
                                        gpointer         user_data);

void
on_treeview_pas_vols_cursor_changed    (GtkTreeView     *treeview,
                                        gpointer         user_data);

void
on_radio_pas_classe_toggled            (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_check_pas_service_toggled           (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_spin_pas_nb_bagages_value_changed   (GtkSpinButton   *spinbutton,
                                        gpointer         user_data);

void
on_btn_pas_calculer_clicked            (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_pas_confirmer_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_pas_vider_clicked               (GtkButton       *button,
                                        gpointer         user_data);

void
on_combo_pas_mes_statut_changed        (GtkComboBox     *combobox,
                                        gpointer         user_data);

void
on_btn_pas_mes_actualiser_clicked      (GtkButton       *button,
                                        gpointer         user_data);

void
on_treeview_pas_mes_res_cursor_changed (GtkTreeView     *treeview,
                                        gpointer         user_data);

void
on_btn_pas_m_enregistrer_clicked       (GtkButton       *button,
                                        gpointer         user_data);

void
on_check_pas_m_service_toggled         (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_spin_pas_m_nb_bagages_value_changed (GtkSpinButton   *spinbutton,
                                        gpointer         user_data);

void
on_combo_pas_a_reservation_changed     (GtkComboBox     *combobox,
                                        gpointer         user_data);

void
on_btn_pas_a_calculer_clicked          (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_pas_a_confirmer_clicked         (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_conflit_ok_clicked              (GtkButton       *button,
                                        gpointer         user_data);
