#ifdef HAVE_CONFIG_H
#include <config.h>
#endif
#include <string.h>
#include <gtk/gtk.h>
#include "interface.h"
#include "support.h"

void initialiser(GtkWidget *w, int passager, const char *cin);

/* ./src/reservation                    : administrateur
   ./src/reservation passager 12345678  : passager        */
int main(int argc, char *argv[])
{
    GtkWidget *w;
    int passager;

    gtk_set_locale();
    gtk_init(&argc, &argv);
    add_pixmap_directory(PACKAGE_DATA_DIR "/" PACKAGE "/pixmaps");

    passager = argc > 1 && !strcmp(argv[1], "passager");
    w = passager ? create_fenetre_reservations_passager() : create_fenetre_reservations();
    initialiser(w, passager, argc > 2 ? argv[2] : NULL);
    gtk_widget_show(w);
    gtk_main();
    return 0;
}
