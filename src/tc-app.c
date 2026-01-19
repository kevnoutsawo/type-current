#include "tc-app.h"
#include "tc-window.h"
#include <gdk/gdk.h>

struct _TcApp
{
  AdwApplication parent_instance;
};

G_DEFINE_TYPE (TcApp, tc_app, ADW_TYPE_APPLICATION)

static void
tc_app_activate (GApplication *app)
{
  TcWindow *win;

  win = tc_window_new (TC_APP (app));
  gtk_window_present (GTK_WINDOW (win));
}

static void
tc_app_startup (GApplication *app)
{
  G_APPLICATION_CLASS (tc_app_parent_class)->startup (app);

  /* Load CSS */
  GtkCssProvider *provider = gtk_css_provider_new ();
  gtk_css_provider_load_from_path (provider, "src/style.css");
  
  gtk_style_context_add_provider_for_display (gdk_display_get_default (),
                                              GTK_STYLE_PROVIDER (provider),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_object_unref (provider);
}

static void
tc_app_class_init (TcAppClass *klass)
{
  GApplicationClass *app_class = G_APPLICATION_CLASS (klass);

  app_class->activate = tc_app_activate;
  app_class->startup = tc_app_startup;
}

static void
tc_app_init (TcApp *self)
{
}

TcApp *
tc_app_new (void)
{
  return g_object_new (TC_TYPE_APP,
                       "application-id", "com.example.TypeCurrent",
                       "flags", G_APPLICATION_DEFAULT_FLAGS,
                       NULL);
}
