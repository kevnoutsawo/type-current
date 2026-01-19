#include "tc-google-fonts.h"
#include "tc-font-object.h"
#include <curl/curl.h>
#include <json-glib/json-glib.h>

struct _TcGoogleFonts
{
  GObject parent_instance;
  
  GListStore *available_model;  /* Fonts from API */
  GListStore *downloaded_model; /* Fonts that have been downloaded */
  char *api_key;
  char *cache_dir;
  gboolean fetched;
};

G_DEFINE_TYPE (TcGoogleFonts, tc_google_fonts, G_TYPE_OBJECT)

/* CURL write callback */
static size_t
write_callback (void *contents, size_t size, size_t nmemb, void *userp)
{
  size_t realsize = size * nmemb;
  GString *str = (GString *) userp;
  g_string_append_len (str, contents, realsize);
  return realsize;
}

static void
load_api_key (TcGoogleFonts *self)
{
  /* Try to load from .env file */
  char *cwd = g_get_current_dir ();
  char *env_path = g_build_filename (cwd, ".env", NULL);
  g_free (cwd);
  
  char *contents = NULL;
  GError *error = NULL;
  
  if (g_file_get_contents (env_path, &contents, NULL, &error))
    {
      /* Parse KEY=VALUE format */
      char **lines = g_strsplit (contents, "\n", -1);
      for (int i = 0; lines[i]; i++)
        {
          if (g_str_has_prefix (lines[i], "GOOGLE_FONTS_API_KEY="))
            {
              self->api_key = g_strdup (lines[i] + strlen ("GOOGLE_FONTS_API_KEY="));
              g_strstrip (self->api_key);
              break;
            }
        }
      g_strfreev (lines);
      g_free (contents);
    }
  else
    {
      g_warning ("Could not read .env file: %s", error->message);
      g_error_free (error);
    }
  
  g_free (env_path);
  
  if (self->api_key)
    g_print ("Loaded Google Fonts API key\n");
  else
    g_warning ("No Google Fonts API key found in .env");
}

static void
ensure_cache_dir (TcGoogleFonts *self)
{
  char *cache_home = g_strdup (g_get_user_cache_dir ());
  self->cache_dir = g_build_filename (cache_home, "type-current", "google-fonts", NULL);
  g_free (cache_home);
  
  g_mkdir_with_parents (self->cache_dir, 0755);
}

static void
load_cached_fonts (TcGoogleFonts *self)
{
  GDir *dir = g_dir_open (self->cache_dir, 0, NULL);
  if (!dir)
    return;
    
  const char *filename;
  while ((filename = g_dir_read_name (dir)))
    {
      if (g_str_has_suffix (filename, ".ttf") || g_str_has_suffix (filename, ".otf"))
        {
          char *path = g_build_filename (self->cache_dir, filename, NULL);
          
          /* Extract family name from filename (remove extension) */
          char *family = g_strdup (filename);
          char *dot = g_strrstr (family, ".");
          if (dot) *dot = '\0';
          
          TcFontObject *obj = tc_font_object_new_from_file (family, "Regular", path);
          g_list_store_append (self->downloaded_model, obj);
          g_object_unref (obj);
          
          g_print ("Loaded cached font: %s\n", family);
          
          g_free (family);
          g_free (path);
        }
    }
  g_dir_close (dir);
}

static void
tc_google_fonts_init (TcGoogleFonts *self)
{
  self->available_model = g_list_store_new (TC_TYPE_FONT_OBJECT);
  self->downloaded_model = g_list_store_new (TC_TYPE_FONT_OBJECT);
  self->fetched = FALSE;
  
  load_api_key (self);
  ensure_cache_dir (self);
  load_cached_fonts (self);
}

static void
tc_google_fonts_finalize (GObject *object)
{
  TcGoogleFonts *self = TC_GOOGLE_FONTS (object);
  
  g_clear_object (&self->available_model);
  g_clear_object (&self->downloaded_model);
  g_free (self->api_key);
  g_free (self->cache_dir);
  
  G_OBJECT_CLASS (tc_google_fonts_parent_class)->finalize (object);
}

static void
tc_google_fonts_class_init (TcGoogleFontsClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  object_class->finalize = tc_google_fonts_finalize;
}

TcGoogleFonts *
tc_google_fonts_get_default (void)
{
  static TcGoogleFonts *instance = NULL;
  
  if (G_UNLIKELY (!instance))
    instance = g_object_new (TC_TYPE_GOOGLE_FONTS, NULL);
    
  return instance;
}

/* Thread function to fetch font list */
static void
fetch_fonts_thread (GTask        *task,
                    gpointer      source_object,
                    gpointer      task_data,
                    GCancellable *cancellable)
{
  TcGoogleFonts *self = TC_GOOGLE_FONTS (source_object);
  
  if (!self->api_key)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "No API key configured");
      return;
    }
  
  CURL *curl = curl_easy_init ();
  if (!curl)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "Failed to initialize CURL");
      return;
    }
  
  char *url = g_strdup_printf (
    "https://www.googleapis.com/webfonts/v1/webfonts?key=%s&sort=popularity",
    self->api_key);
  
  GString *response = g_string_new ("");
  
  curl_easy_setopt (curl, CURLOPT_URL, url);
  curl_easy_setopt (curl, CURLOPT_WRITEFUNCTION, write_callback);
  curl_easy_setopt (curl, CURLOPT_WRITEDATA, response);
  curl_easy_setopt (curl, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt (curl, CURLOPT_TIMEOUT, 30L);
  
  CURLcode res = curl_easy_perform (curl);
  
  if (res != CURLE_OK)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "CURL request failed: %s", curl_easy_strerror (res));
      curl_easy_cleanup (curl);
      g_string_free (response, TRUE);
      g_free (url);
      return;
    }
  
  curl_easy_cleanup (curl);
  g_free (url);
  
  /* Store response for parsing in callback */
  g_task_return_pointer (task, g_string_free (response, FALSE), g_free);
}

static void
fetch_fonts_callback (GObject      *source_object,
                      GAsyncResult *res,
                      gpointer      user_data)
{
  TcGoogleFonts *self = TC_GOOGLE_FONTS (source_object);
  GError *error = NULL;
  
  char *json_data = g_task_propagate_pointer (G_TASK (res), &error);
  
  if (error)
    {
      g_warning ("Failed to fetch Google Fonts: %s", error->message);
      g_error_free (error);
      return;
    }
  
  /* Parse JSON */
  JsonParser *parser = json_parser_new ();
  if (!json_parser_load_from_data (parser, json_data, -1, &error))
    {
      g_warning ("Failed to parse JSON: %s", error->message);
      g_error_free (error);
      g_object_unref (parser);
      g_free (json_data);
      return;
    }
  
  JsonNode *root = json_parser_get_root (parser);
  if (!root || !JSON_NODE_HOLDS_OBJECT (root))
    {
      g_warning ("Invalid JSON response: not an object");
      g_object_unref (parser);
      g_free (json_data);
      return;
    }
  
  JsonObject *root_obj = json_node_get_object (root);
  if (!json_object_has_member (root_obj, "items"))
    {
      g_warning ("Invalid JSON response: no 'items' array");
      g_object_unref (parser);
      g_free (json_data);
      return;
    }
  
  JsonArray *items = json_object_get_array_member (root_obj, "items");
  if (!items)
    {
      g_warning ("Failed to get items array");
      g_object_unref (parser);
      g_free (json_data);
      return;
    }
  
  guint count = json_array_get_length (items);
  g_print ("Fetched %u fonts from Google Fonts API\n", count);
  
  /* Limit to first 100 for performance */
  guint limit = MIN (count, 100);
  
  for (guint i = 0; i < limit; i++)
    {
      JsonObject *font = json_array_get_object_element (items, i);
      const char *family = json_object_get_string_member (font, "family");
      
      /* Get first variant as default */
      JsonArray *variants = json_object_get_array_member (font, "variants");
      const char *variant = "regular";
      if (variants && json_array_get_length (variants) > 0)
        variant = json_array_get_string_element (variants, 0);
      if (!variant || strlen (variant) == 0)
        variant = "regular";
      
      TcFontObject *obj = tc_font_object_new_from_file (family, variant, NULL);
      g_list_store_append (self->available_model, obj);
      g_object_unref (obj);
    }
  
  self->fetched = TRUE;
  
  g_object_unref (parser);
  g_free (json_data);
  
  g_print ("Added %u Google Fonts to model\n", limit);
}

void
tc_google_fonts_fetch_list (TcGoogleFonts       *self,
                            GAsyncReadyCallback  callback,
                            gpointer             user_data)
{
  if (self->fetched)
    {
      g_print ("Already fetched, skipping\n");
      if (callback)
        callback (G_OBJECT (self), NULL, user_data);
      return;
    }
  
  GTask *task = g_task_new (self, NULL, fetch_fonts_callback, callback);
  g_task_run_in_thread (task, fetch_fonts_thread);
  g_object_unref (task);
}

GListModel *
tc_google_fonts_get_model (TcGoogleFonts *self)
{
  return G_LIST_MODEL (self->available_model);
}

GListModel *
tc_google_fonts_get_downloaded_model (TcGoogleFonts *self)
{
  return G_LIST_MODEL (self->downloaded_model);
}

/* Download font thread function */
typedef struct {
  char *family;
  char *variant;
  char *download_url;
} DownloadData;

static void
download_data_free (DownloadData *data)
{
  g_free (data->family);
  g_free (data->variant);
  g_free (data->download_url);
  g_free (data);
}

static void
download_font_thread (GTask        *task,
                      gpointer      source_object,
                      gpointer      task_data,
                      GCancellable *cancellable)
{
  TcGoogleFonts *self = TC_GOOGLE_FONTS (source_object);
  DownloadData *data = (DownloadData *) task_data;
  
  /* First, fetch the font info to get the download URL */
  if (!self->api_key)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "No API key");
      return;
    }
  
  /* Build URL to get font files info */
  char *encoded_family = g_uri_escape_string (data->family, NULL, FALSE);
  char *url = g_strdup_printf (
    "https://www.googleapis.com/webfonts/v1/webfonts?key=%s&family=%s",
    self->api_key, encoded_family);
  g_free (encoded_family);
  
  CURL *curl = curl_easy_init ();
  GString *response = g_string_new ("");
  
  curl_easy_setopt (curl, CURLOPT_URL, url);
  curl_easy_setopt (curl, CURLOPT_WRITEFUNCTION, write_callback);
  curl_easy_setopt (curl, CURLOPT_WRITEDATA, response);
  curl_easy_setopt (curl, CURLOPT_FOLLOWLOCATION, 1L);
  
  CURLcode res = curl_easy_perform (curl);
  curl_easy_cleanup (curl);
  g_free (url);
  
  if (res != CURLE_OK)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "Failed to get font info");
      g_string_free (response, TRUE);
      return;
    }
  
  /* Parse to get file URL */
  JsonParser *parser = json_parser_new ();
  if (!json_parser_load_from_data (parser, response->str, -1, NULL))
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "Failed to parse font info");
      g_object_unref (parser);
      g_string_free (response, TRUE);
      return;
    }
  
  g_string_free (response, TRUE);
  
  JsonNode *root = json_parser_get_root (parser);
  if (!root || !JSON_NODE_HOLDS_OBJECT (root))
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "Invalid API response");
      g_object_unref (parser);
      return;
    }
  
  JsonObject *root_obj = json_node_get_object (root);
  if (!json_object_has_member (root_obj, "items"))
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "Font not found in API");
      g_object_unref (parser);
      return;
    }
  
  JsonArray *items = json_object_get_array_member (root_obj, "items");
  
  if (!items || json_array_get_length (items) == 0)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "Font not found");
      g_object_unref (parser);
      return;
    }
  
  JsonObject *font = json_array_get_object_element (items, 0);
  JsonObject *files = json_object_get_object_member (font, "files");
  
  /* Try to get the specific variant, or fall back to "regular" */
  const char *file_url = NULL;
  if (json_object_has_member (files, data->variant))
    file_url = json_object_get_string_member (files, data->variant);
  else if (json_object_has_member (files, "regular"))
    file_url = json_object_get_string_member (files, "regular");
  else
    {
      /* Get first available */
      GList *members = json_object_get_members (files);
      if (members)
        file_url = json_object_get_string_member (files, members->data);
      g_list_free (members);
    }
  
  if (!file_url)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "No download URL found");
      g_object_unref (parser);
      return;
    }
  
  /* Download the actual font file */
  curl = curl_easy_init ();
  GString *font_data = g_string_new ("");
  
  curl_easy_setopt (curl, CURLOPT_URL, file_url);
  curl_easy_setopt (curl, CURLOPT_WRITEFUNCTION, write_callback);
  curl_easy_setopt (curl, CURLOPT_WRITEDATA, font_data);
  curl_easy_setopt (curl, CURLOPT_FOLLOWLOCATION, 1L);
  
  res = curl_easy_perform (curl);
  curl_easy_cleanup (curl);
  g_object_unref (parser);
  
  if (res != CURLE_OK)
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "Failed to download font file");
      g_string_free (font_data, TRUE);
      return;
    }
  
  /* Save to cache */
  char *safe_family = g_strdelimit (g_strdup (data->family), " ", '_');
  char *filename = g_strdup_printf ("%s.ttf", safe_family);
  char *filepath = g_build_filename (self->cache_dir, filename, NULL);
  g_free (safe_family);
  g_free (filename);
  
  GError *error = NULL;
  if (!g_file_set_contents (filepath, font_data->str, font_data->len, &error))
    {
      g_task_return_new_error (task, G_IO_ERROR, G_IO_ERROR_FAILED,
                               "Failed to save font: %s", error->message);
      g_error_free (error);
      g_string_free (font_data, TRUE);
      g_free (filepath);
      return;
    }
  
  g_string_free (font_data, TRUE);
  g_print ("Downloaded font to: %s\n", filepath);
  
  g_task_return_pointer (task, filepath, g_free);
}

void
tc_google_fonts_download_font (TcGoogleFonts       *self,
                               const char          *family,
                               const char          *variant,
                               GAsyncReadyCallback  callback,
                               gpointer             user_data)
{
  DownloadData *data = g_new0 (DownloadData, 1);
  data->family = g_strdup (family);
  data->variant = g_strdup (variant ? variant : "regular");
  
  GTask *task = g_task_new (self, NULL, callback, user_data);
  g_task_set_task_data (task, data, (GDestroyNotify) download_data_free);
  g_task_run_in_thread (task, download_font_thread);
  g_object_unref (task);
}

char *
tc_google_fonts_download_font_finish (TcGoogleFonts  *self,
                                       GAsyncResult   *res,
                                       GError        **error)
{
  return g_task_propagate_pointer (G_TASK (res), error);
}

void
tc_google_fonts_remove_cached (TcGoogleFonts *self,
                               const char    *family)
{
  char *safe_family = g_strdelimit (g_strdup (family), " ", '_');
  char *filename = g_strdup_printf ("%s.ttf", safe_family);
  char *filepath = g_build_filename (self->cache_dir, filename, NULL);
  g_free (safe_family);
  g_free (filename);
  
  if (g_file_test (filepath, G_FILE_TEST_EXISTS))
    {
      g_remove (filepath);
      g_print ("Removed cached font: %s\n", filepath);
      
      /* Remove from downloaded_model */
      guint n = g_list_model_get_n_items (G_LIST_MODEL (self->downloaded_model));
      for (guint i = 0; i < n; i++)
        {
          TcFontObject *obj = g_list_model_get_item (G_LIST_MODEL (self->downloaded_model), i);
          if (g_strcmp0 (tc_font_object_get_family_name (obj), family) == 0)
            {
              g_list_store_remove (self->downloaded_model, i);
              g_object_unref (obj);
              break;
            }
          g_object_unref (obj);
        }
    }
  
  g_free (filepath);
}
