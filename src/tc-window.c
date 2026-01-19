#include "tc-window.h"
#include "tc-font-manager.h"
#include "tc-font-object.h"
#include "tc-font-card.h"
#include "tc-inspector.h"
#include "tc-google-fonts.h"
#include <fontconfig/fontconfig.h>
#include <pango/pangocairo.h>
#include <pango/pangofc-fontmap.h>

struct _TcWindow
{
  AdwApplicationWindow parent_instance;
  GtkGridView *grid_view;
  GtkSingleSelection *selection;
  TcInspector *inspector;
};

G_DEFINE_TYPE (TcWindow, tc_window, ADW_TYPE_APPLICATION_WINDOW)

static void
tc_window_class_init (TcWindowClass *klass)
{
}

static GtkWidget *
create_sidebar (void)
{
  GtkWidget *page;
  GtkWidget *toolbar_view;
  GtkWidget *header;
  GtkWidget *list_box;

  toolbar_view = adw_toolbar_view_new ();
  
  header = adw_header_bar_new ();
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar_view), header);

  list_box = gtk_list_box_new ();
  gtk_list_box_append (GTK_LIST_BOX (list_box), adw_action_row_new ());
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (gtk_widget_get_first_child (list_box)), "System Fonts");
  
  GtkWidget *row2 = adw_action_row_new ();
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row2), "Local Files");
  gtk_list_box_append (GTK_LIST_BOX (list_box), row2);

  GtkWidget *row3 = adw_action_row_new ();
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row3), "Google Fonts");
  gtk_list_box_append (GTK_LIST_BOX (list_box), row3);

  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar_view), list_box);

  page = GTK_WIDGET (adw_navigation_page_new (toolbar_view, "Sidebar"));
  adw_navigation_page_set_title (ADW_NAVIGATION_PAGE (page), "Sources");
  
  return page;
}

static void
setup_list_item_cb (GtkSignalListItemFactory *factory,
                    GtkListItem              *list_item,
                    gpointer                  user_data)
{
  GtkWidget *card = tc_font_card_new ();
  gtk_list_item_set_child (list_item, card);
}

static void
bind_list_item_cb (GtkSignalListItemFactory *factory,
                   GtkListItem              *list_item,
                   gpointer                  user_data)
{
  GtkWidget *card = gtk_list_item_get_child (list_item);
  TcFontObject *item = gtk_list_item_get_item (list_item);

  tc_font_card_set_item (TC_FONT_CARD (card), item);
}

/* Data for async download callback */
typedef struct {
  TcFontObject *item;
  TcInspector *inspector;
} DownloadCallbackData;

static void
on_google_font_downloaded (GObject      *source_object,
                           GAsyncResult *res,
                           gpointer      user_data)
{
  TcGoogleFonts *gfonts = TC_GOOGLE_FONTS (source_object);
  DownloadCallbackData *data = (DownloadCallbackData *) user_data;
  TcFontObject *item = data->item;
  TcInspector *inspector = data->inspector;
  GError *error = NULL;
  
  char *downloaded_path = tc_google_fonts_download_font_finish (gfonts, res, &error);
  
  if (error)
    {
      g_warning ("Failed to download font: %s", error->message);
      g_error_free (error);
      g_object_unref (item);
      g_free (data);
      return;
    }
    
  if (downloaded_path)
    {
      g_print ("Downloaded to: %s\n", downloaded_path);
      
      /* Update the font object with the file path */
      tc_font_object_set_file_path (item, downloaded_path);
      
      /* Register with FontConfig so we can render it */
      FcConfig *config = FcConfigGetCurrent ();
      if (config)
        {
          FcConfigAppFontAddFile (config, (const FcChar8 *) downloaded_path);
          
          /* Notify FontConfig that config changed */
          FcConfigBuildFonts (config);
          
          /* Invalidate Pango's font map cache to pick up new font */
          PangoCairoFontMap *fontmap = (PangoCairoFontMap *) pango_cairo_font_map_get_default ();
          pango_fc_font_map_config_changed (PANGO_FC_FONT_MAP (fontmap));
          
          g_print ("Font cache invalidated\n");
        }
      
      g_free (downloaded_path);
      
      /* Update the inspector to re-render with the downloaded font */
      g_print ("Updating inspector for %s\n", tc_font_object_get_family_name (item));
      tc_inspector_set_item (inspector, item);
    }
  
  g_object_unref (item);
  g_free (data);
}

static void
on_selected_item_changed (GObject    *object,
                          GParamSpec *pspec,
                          gpointer    user_data)
{
  GtkSingleSelection *selection = GTK_SINGLE_SELECTION (object);
  TcInspector *inspector = TC_INSPECTOR (user_data);
  TcFontObject *item = gtk_single_selection_get_selected_item (selection);
  
  if (!item)
    {
      g_print ("Selection: NULL item\n");
      tc_inspector_set_item (inspector, NULL);
      return;
    }
    
  if (!TC_IS_FONT_OBJECT (item))
    {
      g_print ("Selection: item is not TcFontObject!\n");
      return;
    }
  
  const char *family = tc_font_object_get_family_name (TC_FONT_OBJECT (item));
  const char *face = tc_font_object_get_face_name (TC_FONT_OBJECT (item));
  const char *file_path = tc_font_object_get_file_path (TC_FONT_OBJECT (item));
  PangoFontFamily *pango_family = tc_font_object_get_family (TC_FONT_OBJECT (item));
  
  g_print ("Selection: %s (%s) - path: %s, pango: %s\n", 
           family, face, 
           file_path ? file_path : "NULL",
           pango_family ? "yes" : "no");
           
  tc_inspector_set_item (inspector, TC_FONT_OBJECT (item));
  
  /* Download only if this is a Google Font (no file path AND no Pango family) */
  if (file_path == NULL && pango_family == NULL)
    {
      g_print ("Downloading Google Font: %s\n", family);
      TcGoogleFonts *gfonts = tc_google_fonts_get_default ();
      
      /* Create callback data with item and inspector */
      DownloadCallbackData *data = g_new0 (DownloadCallbackData, 1);
      data->item = g_object_ref (item);
      data->inspector = inspector;
      
      tc_google_fonts_download_font (gfonts, family, face,
                                     on_google_font_downloaded, 
                                     data);
    }
}

static void
on_open_file_response (GObject      *source_object,
                       GAsyncResult *res,
                       gpointer      user_data)
{
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  GFile *file;
  GError *error = NULL;

  file = gtk_file_dialog_open_finish (dialog, res, &error);

  if (error)
    {
      if (!g_error_matches (error, GTK_DIALOG_ERROR, GTK_DIALOG_ERROR_CANCELLED))
        g_warning ("Failed to open file: %s", error->message);
      g_error_free (error);
      return;
    }

  char *path = g_file_get_path (file);
  TcFontManager *font_manager = tc_font_manager_get_default ();
  tc_font_manager_add_local_font (font_manager, path);
  g_free (path);
  g_object_unref (file);
}

static void
on_open_button_clicked (GtkButton *button, gpointer user_data)
{
  GtkWindow *window = GTK_WINDOW (user_data);
  GtkFileDialog *dialog;
  GtkFileFilter *filter;
  GListStore *filters;

  dialog = gtk_file_dialog_new ();
  gtk_file_dialog_set_title (dialog, "Open Font File");

  /* Create font filter */
  filter = gtk_file_filter_new ();
  gtk_file_filter_set_name (filter, "Font Files");
  gtk_file_filter_add_pattern (filter, "*.ttf");
  gtk_file_filter_add_pattern (filter, "*.otf");
  gtk_file_filter_add_pattern (filter, "*.woff");
  gtk_file_filter_add_pattern (filter, "*.woff2");
  gtk_file_filter_add_mime_type (filter, "font/ttf");
  gtk_file_filter_add_mime_type (filter, "font/otf");

  filters = g_list_store_new (GTK_TYPE_FILE_FILTER);
  g_list_store_append (filters, filter);
  gtk_file_dialog_set_filters (dialog, G_LIST_MODEL (filters));
  g_object_unref (filter);
  g_object_unref (filters);

  gtk_file_dialog_open (dialog, window, NULL, on_open_file_response, NULL);
  g_object_unref (dialog);
}

static GtkWidget *
create_main_content (TcWindow *self, TcInspector *inspector)
{
  GtkWidget *layout;
  GtkWidget *header;
  GtkWidget *toggle_inspector_btn;
  GtkWidget *open_btn;
  GtkWidget *scrolled_window;
  GtkGridView *grid_view;
  GtkListItemFactory *factory;
  GtkSelectionModel *selection_model;
  TcFontManager *font_manager;

  layout = adw_toolbar_view_new ();
  
  header = adw_header_bar_new ();
  
  /* Add Open button */
  open_btn = gtk_button_new_from_icon_name ("document-open-symbolic");
  gtk_widget_set_tooltip_text (open_btn, "Open Font File");
  g_signal_connect (open_btn, "clicked", G_CALLBACK (on_open_button_clicked), self);
  adw_header_bar_pack_start (ADW_HEADER_BAR (header), open_btn);
  
  /* Add a button to toggle inspector (placeholder logic for now) */
  toggle_inspector_btn = gtk_toggle_button_new ();
  gtk_button_set_icon_name (GTK_BUTTON (toggle_inspector_btn), "sidebar-show-symbolic");
  adw_header_bar_pack_end (ADW_HEADER_BAR (header), toggle_inspector_btn);

  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (layout), header);

  /* Setup Grid View */
  font_manager = tc_font_manager_get_default ();
  
  /* Use SingleSelection model wrapping the list store */
  GtkSingleSelection *single_sel = gtk_single_selection_new (tc_font_manager_get_model (font_manager));
  gtk_single_selection_set_autoselect (single_sel, TRUE);
  
  /* Connect selection change */
  g_signal_connect (single_sel, "notify::selected-item", G_CALLBACK (on_selected_item_changed), inspector);

  selection_model = GTK_SELECTION_MODEL (single_sel);

  factory = gtk_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_list_item_cb), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_list_item_cb), NULL);

  grid_view = GTK_GRID_VIEW (gtk_grid_view_new (selection_model, factory));
  
  /* Improve grid layout: minimum column width */
  gtk_grid_view_set_min_columns (grid_view, 1);
  gtk_grid_view_set_max_columns (grid_view, 10);

  scrolled_window = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled_window), GTK_WIDGET (grid_view));

  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (layout), scrolled_window);

  return layout;
}

static void
on_sidebar_row_selected (GtkListBox    *box,
                         GtkListBoxRow *row,
                         gpointer       user_data)
{
  TcWindow *self = TC_WINDOW (user_data);
  TcFontManager *font_manager = tc_font_manager_get_default ();
  
  if (!row)
    return;
  
  /* Guard against early calls before widgets are set up */
  if (!self->grid_view)
    return;
    
  int index = gtk_list_box_row_get_index (row);
  
  g_print ("Sidebar row selected: %d\n", index);
  
  if (index == 0)
    {
      /* System Fonts */
      tc_font_manager_set_source (font_manager, TC_FONT_SOURCE_SYSTEM);
      g_print ("Switched to System Fonts\n");
    }
  else if (index == 1)
    {
      /* Local Files */
      tc_font_manager_set_source (font_manager, TC_FONT_SOURCE_LOCAL);
      g_print ("Switched to Local Files (%d fonts)\n", 
               g_list_model_get_n_items (tc_font_manager_get_local_model (font_manager)));
    }
  else if (index == 2)
    {
      /* Google Fonts */
      TcGoogleFonts *gfonts = tc_google_fonts_get_default ();
      tc_font_manager_set_source (font_manager, TC_FONT_SOURCE_GOOGLE);
      
      /* Fetch if not already fetched */
      tc_google_fonts_fetch_list (gfonts, NULL, NULL);
      
      g_print ("Switched to Google Fonts (%d available)\n", 
               g_list_model_get_n_items (tc_google_fonts_get_model (gfonts)));
    }
  else
    {
      return;
    }
  
  /* Only update grid model when actually switching sources */
  GListModel *new_model;
  
  if (index == 2)
    {
      /* Use Google Fonts model */
      TcGoogleFonts *gfonts = tc_google_fonts_get_default ();
      new_model = tc_google_fonts_get_model (gfonts);
    }
  else
    {
      new_model = tc_font_manager_get_model (font_manager);
    }
  
  /* Check if model is different from what's already bound */
  GtkSelectionModel *current_model = gtk_grid_view_get_model (self->grid_view);
  GListModel *underlying_model = NULL;
  
  if (GTK_IS_SINGLE_SELECTION (current_model))
    underlying_model = gtk_single_selection_get_model (GTK_SINGLE_SELECTION (current_model));
  
  if (underlying_model == new_model)
    {
      g_print ("Model unchanged, skipping update\n");
      return;
    }

  g_print ("Switching model, new model has %d items\n", g_list_model_get_n_items (new_model));

  /* Create new selection model - don't auto-select if empty to avoid NULL issues */
  GtkSingleSelection *new_sel = gtk_single_selection_new (g_object_ref (new_model));
  
  if (g_list_model_get_n_items (new_model) > 0)
    gtk_single_selection_set_autoselect (new_sel, TRUE);
  else
    gtk_single_selection_set_autoselect (new_sel, FALSE);
    
  g_signal_connect (new_sel, "notify::selected-item", 
                    G_CALLBACK (on_selected_item_changed), self->inspector);
  
  /* Clear inspector if switching to empty model */
  if (g_list_model_get_n_items (new_model) == 0)
    {
      g_print ("Clearing inspector for empty model\n");
      tc_inspector_set_item (self->inspector, NULL);
      g_print ("Inspector cleared\n");
    }
  
  g_print ("About to set grid view model...\n");
  gtk_grid_view_set_model (self->grid_view, GTK_SELECTION_MODEL (new_sel));
  g_print ("Grid view model set successfully\n");
  
  /* Clear old selection ref if needed - but DON'T unref, grid view may still use it */
  g_print ("About to update selection ref...\n");
  /* Note: We skip unref here to avoid double-free - grid_view takes ownership */
  self->selection = new_sel;
  g_print ("Selection ref updated\n");
}

static void
tc_window_init (TcWindow *self)
{
  GtkWidget *main_toolbar_view;
  GtkWidget *main_header;
  GtkWidget *open_btn;
  GtkWidget *toggle_inspector_btn;
  GtkWidget *content_box;
  GtkWidget *sidebar_box;
  GtkWidget *list_box;
  GtkWidget *paned;
  GtkWidget *grid_scrolled;
  GtkGridView *grid_view;
  GtkListItemFactory *factory;
  GtkSelectionModel *selection_model;
  TcFontManager *font_manager;
  TcInspector *inspector;
  GtkWidget *inspector_widget;

  /* Main toolbar view with single header spanning full width */
  main_toolbar_view = adw_toolbar_view_new ();
  
  /* Single unified header bar */
  main_header = adw_header_bar_new ();
  adw_header_bar_set_title_widget (ADW_HEADER_BAR (main_header), 
                                   gtk_label_new ("TypeCurrent"));
  
  /* Add Open button */
  open_btn = gtk_button_new_from_icon_name ("document-open-symbolic");
  gtk_widget_set_tooltip_text (open_btn, "Open Font File");
  g_signal_connect (open_btn, "clicked", G_CALLBACK (on_open_button_clicked), self);
  adw_header_bar_pack_start (ADW_HEADER_BAR (main_header), open_btn);
  
  /* Add toggle inspector button */
  toggle_inspector_btn = gtk_toggle_button_new ();
  gtk_button_set_icon_name (GTK_BUTTON (toggle_inspector_btn), "sidebar-show-symbolic");
  adw_header_bar_pack_end (ADW_HEADER_BAR (main_header), toggle_inspector_btn);

  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (main_toolbar_view), main_header);

  /* Content: Horizontal box with Sidebar + Paned (Grid + Inspector) */
  content_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);

  /* Sidebar */
  sidebar_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  gtk_widget_set_size_request (sidebar_box, 200, -1);
  gtk_widget_add_css_class (sidebar_box, "sidebar");
  
  list_box = gtk_list_box_new ();
  gtk_widget_add_css_class (list_box, "navigation-sidebar");
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list_box), GTK_SELECTION_SINGLE);
  /* Signal connected later after grid_view is assigned */
  
  GtkWidget *row1 = adw_action_row_new ();
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row1), "System Fonts");
  adw_action_row_set_activatable_widget (ADW_ACTION_ROW (row1), NULL);
  gtk_list_box_append (GTK_LIST_BOX (list_box), row1);
  
  GtkWidget *row2 = adw_action_row_new ();
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row2), "Local Files");
  adw_action_row_set_activatable_widget (ADW_ACTION_ROW (row2), NULL);
  gtk_list_box_append (GTK_LIST_BOX (list_box), row2);

  GtkWidget *row3 = adw_action_row_new ();
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row3), "Google Fonts");
  adw_action_row_set_activatable_widget (ADW_ACTION_ROW (row3), NULL);
  gtk_list_box_append (GTK_LIST_BOX (list_box), row3);
  
  gtk_box_append (GTK_BOX (sidebar_box), list_box);
  gtk_box_append (GTK_BOX (content_box), sidebar_box);

  /* Add separator */
  GtkWidget *sep = gtk_separator_new (GTK_ORIENTATION_VERTICAL);
  gtk_box_append (GTK_BOX (content_box), sep);

  /* Paned: Grid + Inspector */
  paned = gtk_paned_new (GTK_ORIENTATION_HORIZONTAL);
  gtk_paned_set_shrink_start_child (GTK_PANED (paned), FALSE);
  gtk_paned_set_shrink_end_child (GTK_PANED (paned), FALSE);
  gtk_paned_set_resize_start_child (GTK_PANED (paned), TRUE);
  gtk_paned_set_resize_end_child (GTK_PANED (paned), TRUE);
  gtk_widget_set_hexpand (paned, TRUE);

  /* Create Inspector */
  inspector = TC_INSPECTOR (tc_inspector_new ());
  inspector_widget = GTK_WIDGET (inspector);

  /* Setup Grid View */
  font_manager = tc_font_manager_get_default ();
  
  /* Ref the model since SingleSelection takes ownership */
  GtkSingleSelection *single_sel = gtk_single_selection_new (g_object_ref (tc_font_manager_get_model (font_manager)));
  gtk_single_selection_set_autoselect (single_sel, TRUE);
  g_signal_connect (single_sel, "notify::selected-item", G_CALLBACK (on_selected_item_changed), inspector);
  selection_model = GTK_SELECTION_MODEL (single_sel);

  factory = gtk_signal_list_item_factory_new ();
  g_signal_connect (factory, "setup", G_CALLBACK (setup_list_item_cb), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_list_item_cb), NULL);

  grid_view = GTK_GRID_VIEW (gtk_grid_view_new (selection_model, factory));
  gtk_grid_view_set_min_columns (grid_view, 1);
  gtk_grid_view_set_max_columns (grid_view, 10);

  grid_scrolled = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (grid_scrolled), GTK_WIDGET (grid_view));
  
  gtk_paned_set_start_child (GTK_PANED (paned), grid_scrolled);
  
  gtk_widget_set_size_request (inspector_widget, 350, -1);
  gtk_widget_set_hexpand (inspector_widget, TRUE);
  gtk_paned_set_end_child (GTK_PANED (paned), inspector_widget);
  
  gtk_paned_set_position (GTK_PANED (paned), 500);

  gtk_box_append (GTK_BOX (content_box), paned);

  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (main_toolbar_view), content_box);

  adw_application_window_set_content (ADW_APPLICATION_WINDOW (self), main_toolbar_view);
  gtk_window_set_default_size (GTK_WINDOW (self), 1200, 700);
  gtk_window_set_title (GTK_WINDOW (self), "TypeCurrent");

  /* Store refs for later use */
  self->grid_view = grid_view;
  self->selection = single_sel;
  self->inspector = inspector;

  /* Now connect sidebar signal - safe because grid_view is set */
  g_signal_connect (list_box, "row-selected", G_CALLBACK (on_sidebar_row_selected), self);
  gtk_list_box_select_row (GTK_LIST_BOX (list_box), 
                           gtk_list_box_get_row_at_index (GTK_LIST_BOX (list_box), 0));

  /* Initialize Font Manager and load fonts */
  tc_font_manager_reload (font_manager);
}

TcWindow *
tc_window_new (TcApp *app)
{
  return g_object_new (TC_TYPE_WINDOW, "application", app, NULL);
}
