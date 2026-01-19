#pragma once

#include <libadwaita-1/adwaita.h>
#include "tc-font-object.h"

G_BEGIN_DECLS

#define TC_TYPE_INSPECTOR (tc_inspector_get_type())

G_DECLARE_FINAL_TYPE (TcInspector, tc_inspector, TC, INSPECTOR, GtkWidget)

GtkWidget *tc_inspector_new (void);

void tc_inspector_set_item (TcInspector  *self,
                            TcFontObject *item);

G_END_DECLS
