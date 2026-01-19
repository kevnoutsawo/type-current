#pragma once

#include <libadwaita-1/adwaita.h>
#include "tc-font-object.h"

G_BEGIN_DECLS

typedef enum {
  TC_FONT_SOURCE_SYSTEM,
  TC_FONT_SOURCE_LOCAL,
  TC_FONT_SOURCE_GOOGLE,
} TcFontSource;

#define TC_TYPE_FONT_MANAGER (tc_font_manager_get_type())

G_DECLARE_FINAL_TYPE (TcFontManager, tc_font_manager, TC, FONT_MANAGER, GObject)

TcFontManager *tc_font_manager_get_default (void);

GListModel   *tc_font_manager_get_model       (TcFontManager *self);
void          tc_font_manager_reload          (TcFontManager *self);
void          tc_font_manager_set_source      (TcFontManager *self, TcFontSource source);
TcFontSource  tc_font_manager_get_source      (TcFontManager *self);
void          tc_font_manager_add_local_font  (TcFontManager *self, const char *path);
GListModel   *tc_font_manager_get_local_model (TcFontManager *self);

G_END_DECLS
