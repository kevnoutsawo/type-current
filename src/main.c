#include <libadwaita-1/adwaita.h>
#include "tc-app.h"

int
main (int argc, char *argv[])
{
  g_autoptr(TcApp) app = NULL;
  int ret;

  app = tc_app_new ();
  ret = g_application_run (G_APPLICATION (app), argc, argv);

  return ret;
}
