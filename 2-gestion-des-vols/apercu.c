/* Lance les interfaces sans passer par "Build" (lit le fichier .glade). */
#include <string.h>
#include <glade/glade.h>
#include "support.h"

GtkWidget *lookup_widget(GtkWidget *widget, const gchar *widget_name)
{
    GladeXML *xml = glade_get_widget_tree(gtk_widget_get_toplevel(widget));
    return glade_xml_get_widget(xml, widget_name);
}

int main(int argc, char *argv[])
{
    const char *nom = "win_vols_admin";
    GladeXML *xml;
    GtkWidget *win;

    gtk_init(&argc, &argv);
    if (argc > 1 && !strcmp(argv[1], "passager"))
        nom = "win_vols_passager";
    xml = glade_xml_new("pixmaps/apercu.glade", nom, NULL);
    if (!xml)
        return 1;
    win = glade_xml_get_widget(xml, nom);
    gtk_widget_hide(win);
    glade_xml_signal_autoconnect(xml);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_show(win);
    gtk_main();
    return 0;
}
