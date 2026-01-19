#pragma once

#include <libadwaita-1/adwaita.h>
#include "tc-app.h"

G_BEGIN_DECLS

#define TC_TYPE_WINDOW (tc_window_get_type())

G_DECLARE_FINAL_TYPE (TcWindow, tc_window, TC, WINDOW, AdwApplicationWindow)

TcWindow *tc_window_new (TcApp *app);

G_END_DECLS
