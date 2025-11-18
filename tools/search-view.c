/*
 * Copyright © 2020 Zander Brown
 *             2024 Tether Operations Limited
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Authors: Zander Brown <zbrown@gnome.org>
 *          Rudra Pratap Singh <rudrasingh900@gmail.com>
 *          Gotam Gorabh <gautamy672@gmail.com>
 */

#include "search-context.h"

static void
got_query (GObject *source, GAsyncResult *result, gpointer user_data)
{
  g_autoptr (GError) error = NULL;
  gboolean out_searching;

  out_searching = phosh_search_client_query_finish (PHOSH_SEARCH_CLIENT (source), result, &error);

  if (error) {
    g_warning ("Search failed: %s", error->message);
    return;
  }

  if (out_searching)
    g_print ("Searching for new term, wait...\n\n");
}


static gboolean
query_search_term (const char *search_term, gpointer user_data)
{
  PhoshSearchContext *context = PHOSH_SEARCH_CONTEXT (user_data);
  PhoshSearchClient *client = phosh_search_context_get_client (context);
  PhoshSearchResultList *list = phosh_search_context_get_list (context);

  g_return_val_if_fail (PHOSH_IS_SEARCH_CONTEXT (context), FALSE);
  g_return_val_if_fail (PHOSH_IS_SEARCH_CLIENT (client), FALSE);
  g_return_val_if_fail (PHOSH_IS_SEARCH_RESULT_LIST (list), FALSE);

  g_debug ("Search changed dynamically, now searching for \"%s\"...\n", search_term);

  phosh_search_result_list_remove_all (PHOSH_SEARCH_RESULT_LIST (list));
  phosh_search_client_query (PHOSH_SEARCH_CLIENT (client), search_term, got_query, NULL);

  return G_SOURCE_REMOVE;
}


static void
on_search_changed (GtkWidget *search_entry, gpointer user_data)
{
  const char *term = gtk_entry_get_text (GTK_ENTRY (search_entry));

  query_search_term (term, user_data);

  g_print ("Exiting: %s...\n", __func__);
}


static GtkWidget *
create_frame (gpointer item, gpointer user_data)
{
  PhoshSearchResultSource *source = item;
  PhoshSearchContext *context = PHOSH_SEARCH_CONTEXT (user_data);

  GtkWidget *frame = phosh_search_result_frame_new_from_source (source,
                                                                phosh_search_context_get_client (context));

  return frame;
}


static void
on_search_results_changed (PhoshSearchClient *search_client,
                           const char        *source_id,
                           GPtrArray         *results,
                           gpointer           user_data)
{
  /*
   * Each time we enter this function => a search provider (with app-id of `souce_id`)
   * has search results to offer (array of `PhoshSearchResultMeta` objects).
   *
   * For this source, we can add the results.
  */
  g_autoptr (PhoshSearchSource) source_meta = NULL;
  g_autoptr (PhoshSearchResultSource) source = NULL;

  PhoshSearchContext *context;
  GAppInfo *app_info;

  context = PHOSH_SEARCH_CONTEXT (user_data);

  g_return_if_fail (PHOSH_IS_SEARCH_CONTEXT (context));

  app_info = g_hash_table_lookup (phosh_search_context_get_app_info_hash (context), source_id);
  if (!app_info)
    g_warning ("AppInfo not found for source_id: %s", source_id);

  source_meta = phosh_search_source_new (source_id, G_APP_INFO (app_info));
  source = phosh_search_result_source_new (source_meta);

  g_print ("Results source for this call is - %s with a total of %u results\n", source_id, results->len);

  for (int i = 0; i < results->len; i++) {
    g_autoptr (PhoshSearchResultMeta) res_meta = g_ptr_array_index (results, i);
    g_autoptr (PhoshSearchResult) result = phosh_search_result_new (res_meta);

    phosh_search_result_source_add (source, result);

    g_print (" - %s\n", phosh_search_result_meta_get_id (res_meta));
    g_print ("   name: %s\n",
             phosh_search_client_markup_string (search_client, phosh_search_result_meta_get_title (res_meta)));
    if (phosh_search_result_meta_get_icon (res_meta)) {
      g_print ("   gi-t: %s\n", G_OBJECT_TYPE_NAME (phosh_search_result_meta_get_icon (res_meta)));
    }
    if (phosh_search_result_meta_get_clipboard_text (res_meta)) {
      g_print ("   cp-t: %s\n", phosh_search_result_meta_get_clipboard_text (res_meta));
    }
  }

  if (results->len)
    phosh_search_result_list_add (PHOSH_SEARCH_RESULT_LIST (phosh_search_context_get_list (context)), source);

  g_print ("Got %d search results\n", results->len);
}


static void
on_got_search_client (GObject *source, GAsyncResult *result, gpointer user_data)
{
  g_autoptr (GError) error = NULL;
  PhoshSearchContext *context;
  PhoshSearchClient  *client;

  context = PHOSH_SEARCH_CONTEXT (user_data);

  g_return_if_fail (PHOSH_IS_SEARCH_CONTEXT (context));

  client = phosh_search_client_new_finish (source, result, &error);

  if (error) {
    g_warning ("Failed to get search client: %s", error->message);
    return;
  }

  phosh_search_context_set_client (context, client);

  if (PHOSH_IS_SEARCH_CLIENT (client))
    g_debug ("%s: Got search client!\n", __func__);

  g_signal_connect (client, "source-results-changed", G_CALLBACK (on_search_results_changed), user_data);
}


static void
css_setup (void)
{
  GtkCssProvider *provider;
  g_autoptr (GFile) file = NULL;
  g_autoptr (GError) error = NULL;

  provider = gtk_css_provider_new ();
  file = g_file_new_for_uri ("resource:///mobi/phosh/stylesheet/adwaita-dark.css");

  if (!gtk_css_provider_load_from_file (provider, file, &error)) {
    g_warning ("Failed to load CSS file: %s", error->message);
    return;
  }
  gtk_style_context_add_provider_for_screen (gdk_screen_get_default (),
                                             GTK_STYLE_PROVIDER (provider), 600);
}


int
main (int argc, char **argv)
{
  GtkWidget *box;
  GtkWidget *window;
  GtkWidget *listbox;
  GtkWidget *scrolled_window;

  GtkWidget *entry = NULL;
  g_autoptr (GMainLoop) loop = NULL;
  g_autoptr (PhoshSearchContext) context = NULL;

  gtk_init (&argc, &argv);

  css_setup ();

  g_object_set (gtk_settings_get_default (),
                "gtk-application-prefer-dark-theme", TRUE,
                NULL);

  context = phosh_search_context_new ();

  window = gtk_window_new (GTK_WINDOW_TOPLEVEL);

  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 4);

  entry = gtk_search_entry_new ();
  gtk_editable_set_editable (GTK_EDITABLE (entry), TRUE);
  gtk_container_add (GTK_CONTAINER (box), entry);
  g_signal_connect (entry, "search-changed", G_CALLBACK (on_search_changed), context);

  listbox = gtk_list_box_new ();

  scrolled_window = gtk_scrolled_window_new (NULL, NULL);
  gtk_widget_set_visible (scrolled_window, TRUE);
  gtk_widget_set_size_request (GTK_WIDGET (scrolled_window), 360, 720);
  gtk_container_add (GTK_CONTAINER (scrolled_window), listbox);

  gtk_container_add (GTK_CONTAINER (box), scrolled_window);

  phosh_search_client_new (NULL, on_got_search_client, context);

  gtk_list_box_bind_model (GTK_LIST_BOX (listbox),
                           G_LIST_MODEL (phosh_search_context_get_list (context)),
                           create_frame,
                           context,
                           NULL);

  g_signal_connect (window, "delete_event", G_CALLBACK (gtk_main_quit), NULL);

  gtk_container_add (GTK_CONTAINER (window), box);

  gtk_widget_show_all (window);

  gtk_main ();

  return 0;
}
