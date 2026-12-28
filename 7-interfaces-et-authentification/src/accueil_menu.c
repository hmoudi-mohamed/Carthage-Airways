/* Accueil, connexion et menu administrateur.
   Extrait de 5-gestion-des-avions/src/callbacks.c (version complete et compilable). */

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
