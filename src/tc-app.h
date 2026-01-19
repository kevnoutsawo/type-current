#pragma once

#include <libadwaita-1/adwaita.h>

G_BEGIN_DECLS

#define TC_TYPE_APP (tc_app_get_type())

G_DECLARE_FINAL_TYPE (TcApp, tc_app, TC, APP, AdwApplication)

TcApp *tc_app_new (void);

G_END_DECLS
