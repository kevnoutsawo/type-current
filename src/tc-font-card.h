#pragma once

#include <gtk/gtk.h>
#include "tc-font-object.h"

G_BEGIN_DECLS

#define TC_TYPE_FONT_CARD (tc_font_card_get_type())

G_DECLARE_FINAL_TYPE (TcFontCard, tc_font_card, TC, FONT_CARD, GtkWidget)

GtkWidget *tc_font_card_new (void);

void tc_font_card_set_item (TcFontCard   *self,
                            TcFontObject *item);

G_END_DECLS
