#ifndef TC_GOOGLE_FONTS_H
#define TC_GOOGLE_FONTS_H

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define TC_TYPE_GOOGLE_FONTS (tc_google_fonts_get_type ())
G_DECLARE_FINAL_TYPE (TcGoogleFonts, tc_google_fonts, TC, GOOGLE_FONTS, GObject)

TcGoogleFonts  *tc_google_fonts_get_default     (void);
void            tc_google_fonts_fetch_list      (TcGoogleFonts *self,
                                                  GAsyncReadyCallback callback,
                                                  gpointer user_data);
GListModel     *tc_google_fonts_get_model       (TcGoogleFonts *self);
void            tc_google_fonts_download_font   (TcGoogleFonts *self,
                                                  const char *family,
                                                  const char *variant,
                                                  GAsyncReadyCallback callback,
                                                  gpointer user_data);
char           *tc_google_fonts_download_font_finish (TcGoogleFonts *self,
                                                       GAsyncResult *res,
                                                       GError **error);
GListModel     *tc_google_fonts_get_downloaded_model (TcGoogleFonts *self);
void            tc_google_fonts_remove_cached   (TcGoogleFonts *self,
                                                  const char *family);

G_END_DECLS

#endif /* TC_GOOGLE_FONTS_H */
