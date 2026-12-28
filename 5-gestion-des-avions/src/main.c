#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>
#include "callbacks.h"
#include "interface.h"
#include "support.h"

int main(int argc, char *argv[])
{
    GtkWidget *fenetre_accueil;

    gtk_set_locale();
    gtk_init(&argc, &argv);
    add_pixmap_directory(PACKAGE_DATA_DIR "/" PACKAGE "/pixmaps");

    add_pixmap_directory("pixmaps");   /* image de l'accueil, depuis le dossier du projet */

    fenetre_accueil = create_fenetre_accueil();
    gtk_widget_show(fenetre_accueil);

    gtk_main();
    return 0;
}
