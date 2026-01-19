#pragma once

#include <libadwaita-1/adwaita.h>
#include <pango/pango.h>

G_BEGIN_DECLS

#define TC_TYPE_FONT_OBJECT (tc_font_object_get_type())

G_DECLARE_FINAL_TYPE (TcFontObject, tc_font_object, TC, FONT_OBJECT, GObject)

TcFontObject *tc_font_object_new (PangoFontFamily *family,
                                  const char      *face_name);

TcFontObject *tc_font_object_new_from_file (const char *family_name,
                                            const char *face_name,
                                            const char *file_path);

const char *tc_font_object_get_family_name (TcFontObject *self);
const char *tc_font_object_get_face_name   (TcFontObject *self);
const char *tc_font_object_get_file_path   (TcFontObject *self);
void         tc_font_object_set_file_path  (TcFontObject *self, const char *path);
PangoFontFamily *tc_font_object_get_family (TcFontObject *self);

G_END_DECLS
