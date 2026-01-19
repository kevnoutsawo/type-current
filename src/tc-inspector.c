#include "tc-inspector.h"

struct _TcInspector
{
  GtkWidget parent_instance;

  GtkWidget *main_box;
  GtkWidget *name_label;
  GtkWidget *style_label;
  GtkWidget *status_label;  /* Shows "Downloading..." status */
  GtkWidget *spinner;       /* Loading spinner */
  GtkWidget *save_button;   /* Save font to local location */
  GtkWidget *type_tester;
  GtkWidget *waterfall_box;
  TcFontObject *current_item; /* Currently displayed font */
};

G_DEFINE_TYPE (TcInspector, tc_inspector, GTK_TYPE_WIDGET)

static void
tc_inspector_dispose (GObject *object)
{
  TcInspector *self = TC_INSPECTOR (object);

  g_clear_pointer (&self->main_box, gtk_widget_unparent);
  g_clear_object (&self->current_item);

  G_OBJECT_CLASS (tc_inspector_parent_class)->dispose (object);
}

static void
tc_inspector_class_init (TcInspectorClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = tc_inspector_dispose;

  gtk_widget_class_set_layout_manager_type (widget_class, GTK_TYPE_BIN_LAYOUT);
  gtk_widget_class_set_css_name (widget_class, "inspector");
}

static GtkWidget *
create_waterfall_row (int size, const char *sample_text)
{
  GtkWidget *label = gtk_label_new (sample_text);
  gtk_widget_set_halign (label, GTK_ALIGN_START);
  gtk_label_set_wrap (GTK_LABEL (label), TRUE);
  gtk_label_set_selectable (GTK_LABEL (label), TRUE);
  
  /* Store size in data to update font later easily? Or just regen attributes. 
     For now, we will set attributes dynamically in set_item. */
  g_object_set_data (G_OBJECT (label), "point-size", GINT_TO_POINTER (size));
  
  return label;
}

static void
on_save_file_response (GObject      *source_object,
                       GAsyncResult *res,
                       gpointer      user_data)
{
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  TcInspector *self = TC_INSPECTOR (user_data);
  GError *error = NULL;
  
  GFile *dest_file = gtk_file_dialog_save_finish (dialog, res, &error);
  
  if (error)
    {
      if (!g_error_matches (error, GTK_DIALOG_ERROR, GTK_DIALOG_ERROR_CANCELLED))
        g_warning ("Save dialog error: %s", error->message);
      g_error_free (error);
      return;
    }
  
  if (!dest_file || !self->current_item)
    return;
  
  const char *source_path = tc_font_object_get_file_path (self->current_item);
  if (!source_path)
    {
      g_warning ("No source file to copy");
      g_object_unref (dest_file);
      return;
    }
  
  /* Copy the font file */
  GFile *source_file = g_file_new_for_path (source_path);
  
  if (g_file_copy (source_file, dest_file, 
                   G_FILE_COPY_OVERWRITE, NULL, NULL, NULL, &error))
    {
      char *dest_path = g_file_get_path (dest_file);
      g_print ("Font saved to: %s\n", dest_path);
      g_free (dest_path);
    }
  else
    {
      g_warning ("Failed to save font: %s", error->message);
      g_error_free (error);
    }
  
  g_object_unref (source_file);
  g_object_unref (dest_file);
}

static void
on_save_button_clicked (GtkButton *button, gpointer user_data)
{
  TcInspector *self = TC_INSPECTOR (user_data);
  
  if (!self->current_item)
    return;
  
  const char *file_path = tc_font_object_get_file_path (self->current_item);
  if (!file_path)
    return; /* No file to save */
  
  /* Get the filename from the source path */
  char *basename = g_path_get_basename (file_path);
  
  GtkFileDialog *dialog = gtk_file_dialog_new ();
  gtk_file_dialog_set_title (dialog, "Save Font");
  gtk_file_dialog_set_initial_name (dialog, basename);
  
  GtkWindow *window = GTK_WINDOW (gtk_widget_get_root (GTK_WIDGET (self)));
  
  gtk_file_dialog_save (dialog, window, NULL, on_save_file_response, self);
  
  g_free (basename);
  g_object_unref (dialog);
}

static void
tc_inspector_init (TcInspector *self)
{
  /* Scrolled Window */
  GtkWidget *scrolled = gtk_scrolled_window_new ();
  gtk_widget_set_parent (scrolled, GTK_WIDGET (self));

  self->main_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 24);
  gtk_widget_set_margin_top (self->main_box, 24);
  gtk_widget_set_margin_bottom (self->main_box, 24);
  gtk_widget_set_margin_start (self->main_box, 24);
  gtk_widget_set_margin_end (self->main_box, 24);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), self->main_box);

  /* Header */
  GtkWidget *header_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  gtk_box_append (GTK_BOX (self->main_box), header_box);

  self->name_label = gtk_label_new ("Select a font");
  gtk_widget_set_halign (self->name_label, GTK_ALIGN_START);
  gtk_widget_add_css_class (self->name_label, "title-2");
  gtk_box_append (GTK_BOX (header_box), self->name_label);

  self->style_label = gtk_label_new ("");
  gtk_widget_set_halign (self->style_label, GTK_ALIGN_START);
  gtk_widget_add_css_class (self->style_label, "dim-label");
  gtk_box_append (GTK_BOX (header_box), self->style_label);

  /* Status box with spinner for loading feedback */
  GtkWidget *status_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
  gtk_widget_set_halign (status_box, GTK_ALIGN_START);
  gtk_box_append (GTK_BOX (header_box), status_box);
  
  self->spinner = gtk_spinner_new ();
  gtk_box_append (GTK_BOX (status_box), self->spinner);
  gtk_widget_set_visible (self->spinner, FALSE);
  
  self->status_label = gtk_label_new ("");
  gtk_widget_add_css_class (self->status_label, "dim-label");
  gtk_box_append (GTK_BOX (status_box), self->status_label);
  gtk_widget_set_visible (self->status_label, FALSE);

  /* Save button */
  self->save_button = gtk_button_new_with_label ("Save Font");
  gtk_widget_set_halign (self->save_button, GTK_ALIGN_START);
  gtk_widget_add_css_class (self->save_button, "pill");
  gtk_widget_set_margin_top (self->save_button, 8);
  gtk_box_append (GTK_BOX (header_box), self->save_button);
  gtk_widget_set_visible (self->save_button, FALSE);
  g_signal_connect (self->save_button, "clicked", G_CALLBACK (on_save_button_clicked), self);

  /* Type Tester */
  GtkWidget *tester_group = adw_preferences_group_new ();
  adw_preferences_group_set_title (ADW_PREFERENCES_GROUP (tester_group), "Type Tester");
  gtk_box_append (GTK_BOX (self->main_box), tester_group);

  self->type_tester = gtk_text_view_new ();
  gtk_text_buffer_set_text (gtk_text_view_get_buffer (GTK_TEXT_VIEW (self->type_tester)), 
                            "Fast. Fluid. Current.\nThe quick brown fox jumps over the lazy dog.", -1);
  gtk_widget_set_size_request (self->type_tester, -1, 150);
  gtk_widget_add_css_class (self->type_tester, "card"); /* Use card style for background */
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (tester_group), self->type_tester);

  /* Waterfall */
  GtkWidget *waterfall_group = adw_preferences_group_new ();
  adw_preferences_group_set_title (ADW_PREFERENCES_GROUP (waterfall_group), "Waterfall");
  gtk_box_append (GTK_BOX (self->main_box), waterfall_group);

  self->waterfall_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (waterfall_group), self->waterfall_box);

  int sizes[] = {12, 18, 24, 36, 48, 72};
  const char *sample = "sphinx of black quartz judge my vow";
  
  for (unsigned long i = 0; i < G_N_ELEMENTS (sizes); i++)
    {
      GtkWidget *row = create_waterfall_row (sizes[i], sample);
      gtk_box_append (GTK_BOX (self->waterfall_box), row);
    }
}

GtkWidget *
tc_inspector_new (void)
{
  return g_object_new (TC_TYPE_INSPECTOR, NULL);
}

/* Parse face name to get PangoWeight and PangoStyle */
static void
parse_face_name (const char *face, PangoWeight *weight, PangoStyle *style)
{
  *weight = PANGO_WEIGHT_NORMAL;
  *style = PANGO_STYLE_NORMAL;
  
  if (!face)
    return;
  
  /* Check for italic/oblique */
  if (g_strstr_len (face, -1, "Italic") || g_strstr_len (face, -1, "italic"))
    *style = PANGO_STYLE_ITALIC;
  else if (g_strstr_len (face, -1, "Oblique") || g_strstr_len (face, -1, "oblique"))
    *style = PANGO_STYLE_OBLIQUE;
  
  /* Check for weight (order matters - check longer names first) */
  if (g_strstr_len (face, -1, "Thin") || g_strstr_len (face, -1, "Hairline"))
    *weight = PANGO_WEIGHT_THIN;
  else if (g_strstr_len (face, -1, "ExtraLight") || g_strstr_len (face, -1, "UltraLight"))
    *weight = PANGO_WEIGHT_ULTRALIGHT;
  else if (g_strstr_len (face, -1, "Light"))
    *weight = PANGO_WEIGHT_LIGHT;
  else if (g_strstr_len (face, -1, "Medium"))
    *weight = PANGO_WEIGHT_MEDIUM;
  else if (g_strstr_len (face, -1, "SemiBold") || g_strstr_len (face, -1, "DemiBold"))
    *weight = PANGO_WEIGHT_SEMIBOLD;
  else if (g_strstr_len (face, -1, "ExtraBold") || g_strstr_len (face, -1, "UltraBold"))
    *weight = PANGO_WEIGHT_ULTRABOLD;
  else if (g_strstr_len (face, -1, "Bold"))
    *weight = PANGO_WEIGHT_BOLD;
  else if (g_strstr_len (face, -1, "Black") || g_strstr_len (face, -1, "Heavy"))
    *weight = PANGO_WEIGHT_HEAVY;
}

static void
update_label_font (GtkWidget *label, const char *family, const char *face, int size)
{
  PangoFontDescription *desc = pango_font_description_new ();
  PangoWeight weight;
  PangoStyle style;
  
  parse_face_name (face, &weight, &style);
  
  pango_font_description_set_family (desc, family);
  pango_font_description_set_weight (desc, weight);
  pango_font_description_set_style (desc, style);
  pango_font_description_set_absolute_size (desc, size * PANGO_SCALE);
  
  PangoAttrList *attrs = pango_attr_list_new ();
  PangoAttribute *attr = pango_attr_font_desc_new (desc);
  pango_attr_list_insert (attrs, attr);
  
  gtk_label_set_attributes (GTK_LABEL (label), attrs);
  
  pango_attr_list_unref (attrs);
  pango_font_description_free (desc);
}

static void
update_textview_font (GtkWidget *textview, const char *family, const char *face, int size)
{
  GtkTextBuffer *buffer = gtk_text_view_get_buffer (GTK_TEXT_VIEW (textview));
  GtkTextTagTable *table = gtk_text_buffer_get_tag_table (buffer);
  GtkTextTag *tag = gtk_text_tag_table_lookup (table, "font_override");
  
  PangoWeight weight;
  PangoStyle style;
  parse_face_name (face, &weight, &style);

  PangoFontDescription *desc = pango_font_description_new ();
  pango_font_description_set_family (desc, family);
  pango_font_description_set_weight (desc, weight);
  pango_font_description_set_style (desc, style);
  pango_font_description_set_absolute_size (desc, size * PANGO_SCALE);
  
  if (!tag)
    {
      tag = gtk_text_buffer_create_tag (buffer, "font_override", 
                                        "font-desc", desc, 
                                        NULL);
    }
  else
    {
      g_object_set (tag, "font-desc", desc, NULL);
    }

  /* Apply tag to the whole buffer */
  GtkTextIter start, end;
  gtk_text_buffer_get_bounds (buffer, &start, &end);
  gtk_text_buffer_apply_tag (buffer, tag, &start, &end);

  pango_font_description_free (desc);
}

void
tc_inspector_set_item (TcInspector  *self,
                       TcFontObject *item)
{
  g_return_if_fail (TC_IS_INSPECTOR (self));
  g_return_if_fail (item == NULL || TC_IS_FONT_OBJECT (item));

  /* Update current item reference */
  g_clear_object (&self->current_item);
  if (item)
    self->current_item = g_object_ref (item);

  if (item == NULL)
    {
      gtk_label_set_text (GTK_LABEL (self->name_label), "No Selection");
      gtk_label_set_text (GTK_LABEL (self->style_label), "");
      gtk_widget_set_visible (self->spinner, FALSE);
      gtk_spinner_stop (GTK_SPINNER (self->spinner));
      gtk_widget_set_visible (self->status_label, FALSE);
      gtk_widget_set_visible (self->save_button, FALSE);
      return;
    }

  const char *family = tc_font_object_get_family_name (item);
  const char *face = tc_font_object_get_face_name (item);
  const char *file_path = tc_font_object_get_file_path (item);
  PangoFontFamily *pango_family = tc_font_object_get_family (item);

  gtk_label_set_text (GTK_LABEL (self->name_label), family);
  gtk_label_set_text (GTK_LABEL (self->style_label), face);

  /* Check if font is available (has file_path OR PangoFontFamily) */
  gboolean font_ready = (file_path != NULL) || (pango_family != NULL);
  
  if (!font_ready)
    {
      /* Show loading state for Google Fonts being downloaded */
      gtk_widget_set_visible (self->spinner, TRUE);
      gtk_spinner_start (GTK_SPINNER (self->spinner));
      gtk_label_set_text (GTK_LABEL (self->status_label), "Downloading...");
      gtk_widget_set_visible (self->status_label, TRUE);
      gtk_widget_set_visible (self->save_button, FALSE);
    }
  else
    {
      /* Hide loading state */
      gtk_widget_set_visible (self->spinner, FALSE);
      gtk_spinner_stop (GTK_SPINNER (self->spinner));
      gtk_widget_set_visible (self->status_label, FALSE);
      
      /* Show save button if font has a file path */
      gtk_widget_set_visible (self->save_button, file_path != NULL);
    }

  /* Update Type Tester */
  update_textview_font (self->type_tester, family, face, 24);

  /* Update Waterfall */
  GtkWidget *child = gtk_widget_get_first_child (self->waterfall_box);
  while (child)
    {
      if (GTK_IS_LABEL (child))
        {
          int size = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (child), "point-size"));
          update_label_font (child, family, face, size);
        }
      child = gtk_widget_get_next_sibling (child);
    }
}
