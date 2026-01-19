#include "tc-font-card.h"
#include <pango/pango.h>

struct _TcFontCard
{
  GtkWidget parent_instance;

  GtkWidget *preview_label;
  GtkWidget *name_label;
  GtkWidget *style_label;
  GtkWidget *box;
};

G_DEFINE_TYPE (TcFontCard, tc_font_card, GTK_TYPE_WIDGET)

static void
tc_font_card_dispose (GObject *object)
{
  TcFontCard *self = TC_FONT_CARD (object);

  g_clear_pointer (&self->box, gtk_widget_unparent);

  G_OBJECT_CLASS (tc_font_card_parent_class)->dispose (object);
}

static void
tc_font_card_class_init (TcFontCardClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = tc_font_card_dispose;

  gtk_widget_class_set_layout_manager_type (widget_class, GTK_TYPE_BIN_LAYOUT);
  /* Add CSS class for styling */
  gtk_widget_class_set_css_name (widget_class, "fontcard");
}

static void
tc_font_card_init (TcFontCard *self)
{
  self->box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 8);
  gtk_widget_set_parent (self->box, GTK_WIDGET (self));

  /* Set minimum size for the card */
  gtk_widget_set_size_request (GTK_WIDGET (self), 200, 120);

  /* Card styling container */
  gtk_widget_set_margin_top (GTK_WIDGET (self), 8);
  gtk_widget_set_margin_bottom (GTK_WIDGET (self), 8);
  gtk_widget_set_margin_start (GTK_WIDGET (self), 8);
  gtk_widget_set_margin_end (GTK_WIDGET (self), 8);

  /* Preview */
  self->preview_label = gtk_label_new ("Aa");
  gtk_widget_set_vexpand (self->preview_label, TRUE);
  gtk_widget_set_valign (self->preview_label, GTK_ALIGN_CENTER);
  gtk_label_set_wrap (GTK_LABEL (self->preview_label), FALSE);
  gtk_widget_add_css_class (self->preview_label, "preview-text");
  gtk_box_append (GTK_BOX (self->box), self->preview_label);

  /* Metadata Box */
  GtkWidget *meta_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 2);
  gtk_box_append (GTK_BOX (self->box), meta_box);

  /* Name */
  self->name_label = gtk_label_new (NULL);
  gtk_widget_set_hexpand (self->name_label, TRUE);
  gtk_widget_set_halign (self->name_label, GTK_ALIGN_START);
  gtk_label_set_ellipsize (GTK_LABEL (self->name_label), PANGO_ELLIPSIZE_END);
  gtk_widget_add_css_class (self->name_label, "heading");
  gtk_box_append (GTK_BOX (meta_box), self->name_label);

  /* Style (e.g. "Regular") */
  self->style_label = gtk_label_new (NULL);
  gtk_widget_set_halign (self->style_label, GTK_ALIGN_START);
  gtk_widget_add_css_class (self->style_label, "dim-label");
  gtk_box_append (GTK_BOX (meta_box), self->style_label);
}

GtkWidget *
tc_font_card_new (void)
{
  return g_object_new (TC_TYPE_FONT_CARD, NULL);
}

void
tc_font_card_set_item (TcFontCard   *self,
                       TcFontObject *item)
{
  g_return_if_fail (TC_IS_FONT_CARD (self));
  g_return_if_fail (item == NULL || TC_IS_FONT_OBJECT (item));

  if (item == NULL)
    {
      gtk_label_set_text (GTK_LABEL (self->name_label), "");
      gtk_label_set_text (GTK_LABEL (self->style_label), "");
      return;
    }

  const char *family = tc_font_object_get_family_name (item);
  const char *face   = tc_font_object_get_face_name (item);

  gtk_label_set_text (GTK_LABEL (self->name_label), family);
  gtk_label_set_text (GTK_LABEL (self->style_label), face);

  /* Set custom font for preview */
  /* We construct a PangoFontDescription string */
  char *font_desc_str = g_strdup_printf ("%s 48", family);
  PangoFontDescription *desc = pango_font_description_from_string (font_desc_str);
  
  /* Reset previous attributes */
  gtk_label_set_attributes (GTK_LABEL (self->preview_label), NULL);
  
  /* Apply new font description */
  PangoAttrList *attrs = pango_attr_list_new ();
  PangoAttribute *attr_font = pango_attr_font_desc_new (desc);
  pango_attr_list_insert (attrs, attr_font);
  gtk_label_set_attributes (GTK_LABEL (self->preview_label), attrs);

  pango_attr_list_unref (attrs);
  pango_font_description_free (desc);
  g_free (font_desc_str);
}
