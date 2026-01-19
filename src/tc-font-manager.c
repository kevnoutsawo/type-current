#include "tc-font-manager.h"
#include <pango/pangocairo.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <fontconfig/fontconfig.h>

struct _TcFontManager
{
  GObject parent_instance;
  GListStore *system_model;
  GListStore *local_model;
  TcFontSource current_source;
  FT_Library ft_library;
};

G_DEFINE_TYPE (TcFontManager, tc_font_manager, G_TYPE_OBJECT)

static void
tc_font_manager_finalize (GObject *object)
{
  TcFontManager *self = TC_FONT_MANAGER (object);

  g_object_unref (self->system_model);
  g_object_unref (self->local_model);
  
  if (self->ft_library)
    FT_Done_FreeType (self->ft_library);

  G_OBJECT_CLASS (tc_font_manager_parent_class)->finalize (object);
}

static void
tc_font_manager_class_init (TcFontManagerClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = tc_font_manager_finalize;
}

static void
tc_font_manager_init (TcFontManager *self)
{
  self->system_model = g_list_store_new (TC_TYPE_FONT_OBJECT);
  self->local_model = g_list_store_new (TC_TYPE_FONT_OBJECT);
  self->current_source = TC_FONT_SOURCE_SYSTEM;
  
  /* Initialize FreeType */
  if (FT_Init_FreeType (&self->ft_library) != 0)
    {
      g_warning ("Failed to initialize FreeType library");
      self->ft_library = NULL;
    }
}

static void
enumerate_fonts_thread (GTask        *task,
                        gpointer      source_object,
                        gpointer      task_data,
                        GCancellable *cancellable)
{
  PangoFontMap *font_map = pango_cairo_font_map_get_default ();
  PangoFontFamily **families = NULL;
  int n_families = 0;
  GList *list = NULL;

  pango_font_map_list_families (font_map, &families, &n_families);

  for (int i = 0; i < n_families; i++)
    {
      TcFontObject *obj = tc_font_object_new (families[i], "Regular");
      list = g_list_prepend (list, obj);
    }
  
  g_free (families);

  g_task_return_pointer (task, list, (GDestroyNotify) g_list_free);
}

static void
enumerate_fonts_callback (GObject      *source_object,
                          GAsyncResult *res,
                          gpointer      user_data)
{
  TcFontManager *self = TC_FONT_MANAGER (source_object);
  GList *list;
  GList *l;
  GError *error = NULL;

  list = g_task_propagate_pointer (G_TASK (res), &error);

  if (error)
    {
      g_warning ("Failed to load fonts: %s", error->message);
      g_error_free (error);
      return;
    }

  g_list_store_remove_all (self->system_model);

  for (l = list; l != NULL; l = l->next)
    {
      TcFontObject *obj = TC_FONT_OBJECT (l->data);
      g_list_store_append (self->system_model, obj);
      g_object_unref (obj);
    }

  g_print ("Loaded %d system fonts.\n", g_list_model_get_n_items (G_LIST_MODEL (self->system_model)));
}

void
tc_font_manager_reload (TcFontManager *self)
{
  GTask *task;

  task = g_task_new (self, NULL, enumerate_fonts_callback, NULL);
  g_task_run_in_thread (task, enumerate_fonts_thread);
  g_object_unref (task);
}

GListModel *
tc_font_manager_get_model (TcFontManager *self)
{
  if (self->current_source == TC_FONT_SOURCE_LOCAL)
    return G_LIST_MODEL (self->local_model);
  else
    return G_LIST_MODEL (self->system_model);
}

GListModel *
tc_font_manager_get_local_model (TcFontManager *self)
{
  return G_LIST_MODEL (self->local_model);
}

void
tc_font_manager_set_source (TcFontManager *self, TcFontSource source)
{
  self->current_source = source;
}

TcFontSource
tc_font_manager_get_source (TcFontManager *self)
{
  return self->current_source;
}

void
tc_font_manager_add_local_font (TcFontManager *self, const char *path)
{
  FT_Face face;
  
  if (!self->ft_library)
    {
      g_warning ("FreeType not initialized");
      return;
    }
    
  if (FT_New_Face (self->ft_library, path, 0, &face) != 0)
    {
      g_warning ("Failed to load font: %s", path);
      return;
    }
  
  const char *family_name = face->family_name ? face->family_name : "Unknown";
  const char *style_name = face->style_name ? face->style_name : "Regular";
  
  /* Register the font with FontConfig so Pango can use it for rendering */
  FcConfig *config = FcConfigGetCurrent ();
  if (config)
    {
      FcBool result = FcConfigAppFontAddFile (config, (const FcChar8 *) path);
      if (result)
        g_print ("Registered font with FontConfig: %s\n", path);
      else
        g_warning ("Failed to register font with FontConfig: %s", path);
    }
  
  /* Create a TcFontObject for local font (without PangoFontFamily) */
  TcFontObject *obj = tc_font_object_new_from_file (family_name, style_name, path);
  g_list_store_append (self->local_model, obj);
  g_object_unref (obj);
  
  FT_Done_Face (face);
  
  g_print ("Added local font: %s (%s)\n", family_name, style_name);
}

TcFontManager *
tc_font_manager_get_default (void)
{
  static TcFontManager *instance = NULL;

  if (G_UNLIKELY (!instance))
    instance = g_object_new (TC_TYPE_FONT_MANAGER, NULL);

  return instance;
}
