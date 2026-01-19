#include "tc-font-object.h"

struct _TcFontObject
{
  GObject parent_instance;

  char *family_name;
  char *face_name;
  char *file_path;
  PangoFontFamily *family; /* Helper for retrieving Pango object later */
};

G_DEFINE_TYPE (TcFontObject, tc_font_object, G_TYPE_OBJECT)

enum {
  PROP_0,
  PROP_FAMILY_NAME,
  PROP_FACE_NAME,
  N_PROPS
};

static GParamSpec *props[N_PROPS];

static void
tc_font_object_finalize (GObject *object)
{
  TcFontObject *self = TC_FONT_OBJECT (object);

  g_free (self->family_name);
  g_free (self->face_name);
  g_free (self->file_path);
  /* PangoFontFamily is owned by the PangoFontMap usually, but we might ref it if needed. 
     For now, assume PangoContext/Map lifetime > this object or we ref it. 
     Pango objects are GObjects, so we should unref. */
  if (self->family)
    g_object_unref (self->family);

  G_OBJECT_CLASS (tc_font_object_parent_class)->finalize (object);
}

static void
tc_font_object_get_property (GObject    *object,
                             guint       prop_id,
                             GValue     *value,
                             GParamSpec *pspec)
{
  TcFontObject *self = TC_FONT_OBJECT (object);

  switch (prop_id)
    {
    case PROP_FAMILY_NAME:
      g_value_set_string (value, self->family_name);
      break;
    case PROP_FACE_NAME:
      g_value_set_string (value, self->face_name);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
tc_font_object_set_property (GObject      *object,
                             guint         prop_id,
                             const GValue *value,
                             GParamSpec   *pspec)
{
  TcFontObject *self = TC_FONT_OBJECT (object);

  switch (prop_id)
    {
    case PROP_FAMILY_NAME:
      self->family_name = g_value_dup_string (value);
      break;
    case PROP_FACE_NAME:
      self->face_name = g_value_dup_string (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
    }
}

static void
tc_font_object_class_init (TcFontObjectClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = tc_font_object_finalize;
  object_class->get_property = tc_font_object_get_property;
  object_class->set_property = tc_font_object_set_property;

  props[PROP_FAMILY_NAME] =
    g_param_spec_string ("family-name",
                         "Family Name",
                         "Font Family Name",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  props[PROP_FACE_NAME] =
    g_param_spec_string ("face-name",
                         "Face Name",
                         "Font Face Name",
                         NULL,
                         G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, props);
}

static void
tc_font_object_init (TcFontObject *self)
{
}

TcFontObject *
tc_font_object_new (PangoFontFamily *family,
                    const char      *face_name)
{
  TcFontObject *obj;
  const char *family_name = pango_font_family_get_name (family);

  obj = g_object_new (TC_TYPE_FONT_OBJECT,
                      "family-name", family_name,
                      "face-name", face_name,
                      NULL);

  if (family)
    {
      obj->family = family;
      g_object_ref (obj->family);
    }

  return obj;
}

const char *
tc_font_object_get_family_name (TcFontObject *self)
{
  g_return_val_if_fail (TC_IS_FONT_OBJECT (self), NULL);
  return self->family_name;
}

const char *
tc_font_object_get_face_name (TcFontObject *self)
{
  g_return_val_if_fail (TC_IS_FONT_OBJECT (self), NULL);
  return self->face_name;
}

PangoFontFamily *
tc_font_object_get_family (TcFontObject *self)
{
  g_return_val_if_fail (TC_IS_FONT_OBJECT (self), NULL);
  return self->family;
}

const char *
tc_font_object_get_file_path (TcFontObject *self)
{
  g_return_val_if_fail (TC_IS_FONT_OBJECT (self), NULL);
  return self->file_path;
}

void
tc_font_object_set_file_path (TcFontObject *self, const char *path)
{
  g_return_if_fail (TC_IS_FONT_OBJECT (self));
  g_free (self->file_path);
  self->file_path = g_strdup (path);
}

TcFontObject *
tc_font_object_new_from_file (const char *family_name,
                              const char *face_name,
                              const char *file_path)
{
  TcFontObject *obj;

  obj = g_object_new (TC_TYPE_FONT_OBJECT,
                      "family-name", family_name,
                      "face-name", face_name,
                      NULL);

  obj->file_path = g_strdup (file_path);
  obj->family = NULL;

  return obj;
}
