/*
 * Copyright (C) 2025 Tether Operations Limited
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Gotam Gorabh <gautamy672@gmail.com>
 */

#include "search-context.h"

#include <gio/gio.h>
#include <glib/gi18n.h>

struct _PhoshSearchContext
{
  GObject                parent_instance;

  PhoshSearchResultList *list;
  PhoshSearchClient     *client;
  GHashTable            *app_info_hash;

  GList                 *item;
  GList                 *ini_files;
  const char *const     *data_dirs;
};

G_DEFINE_TYPE (PhoshSearchContext, phosh_search_context, G_TYPE_OBJECT)

static void
phosh_search_context_dispose (GObject *object)
{
  PhoshSearchContext *self = PHOSH_SEARCH_CONTEXT (object);

  if (self->app_info_hash)
  {
    g_hash_table_destroy (self->app_info_hash);
    self->app_info_hash = NULL;
  }
  g_clear_object (&self->list);
  g_clear_object (&self->client);
  g_clear_object (&self->app_info_hash);

  g_clear_object (&self->item);

  G_OBJECT_CLASS (phosh_search_context_parent_class)->dispose (object);
}


static void
phosh_search_context_class_init (PhoshSearchContextClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS(klass);
  object_class->dispose = phosh_search_context_dispose;
}


static void
phosh_search_context_init (PhoshSearchContext *self)
{
  self->list = phosh_search_result_list_new ();

  self->app_info_hash = g_hash_table_new_full (g_str_hash,
                                               g_str_equal,
                                               g_free,
                                               g_object_unref);

  self->data_dirs = g_get_system_data_dirs ();

  for (int i = 0; self->data_dirs[i] != NULL; i++) {
    g_autofree char *dir_path = g_build_path ("/", self->data_dirs[i], "gnome-shell", "search-providers", NULL);
    g_autoptr (GDir) dir = g_dir_open (dir_path, 0, NULL);
    if (dir) {
      const char *filename = NULL;
      while ((filename = g_dir_read_name (dir)) != NULL) {
        if (g_str_has_suffix (filename, ".ini")) {
          gchar *file_path = g_build_filename (dir_path, filename, NULL);
          self->ini_files = g_list_append (self->ini_files, file_path);
        }
      }
    }
  }

  for (self->item = self->ini_files; self->item != NULL; self->item = self->item->next) {
    g_autofree char *file_path = (gchar *)self->item->data;
    g_autoptr (GKeyFile) keyfile = g_key_file_new ();
    g_autoptr (GError) error = NULL;

    if (g_key_file_load_from_file (keyfile, file_path, G_KEY_FILE_NONE, &error)) {
      g_autofree char *object_path = g_key_file_get_string (keyfile,
                                                            "Shell Search Provider",
                                                            "ObjectPath",
                                                            NULL);
      g_autofree char *desktop_id = g_key_file_get_string (keyfile,
                                                           "Shell Search Provider",
                                                           "DesktopId",
                                                           NULL);

      if (object_path && desktop_id) {
        GAppInfo *app_info = G_APP_INFO (g_desktop_app_info_new (desktop_id));
        g_hash_table_insert (self->app_info_hash, g_steal_pointer (&object_path), app_info);
      }
    } else {
        g_debug ("Failed to load key file %s: %s", file_path, error->message);
    }
  }
}


PhoshSearchContext *
phosh_search_context_new (void)
{
  return g_object_new (PHOSH_TYPE_SEARCH_CONTEXT, NULL);
}


PhoshSearchResultList *
phosh_search_context_get_list (PhoshSearchContext *self)
{
  g_return_val_if_fail (PHOSH_IS_SEARCH_CONTEXT (self), NULL);

  return self->list;
}


void
phosh_search_context_set_client (PhoshSearchContext *self, PhoshSearchClient *client)
{
  g_return_if_fail (PHOSH_IS_SEARCH_CONTEXT (self));
  g_return_if_fail (PHOSH_IS_SEARCH_CLIENT (client));

  g_set_object (&self->client, client);
}


PhoshSearchClient *
phosh_search_context_get_client (PhoshSearchContext *self)
{
  g_return_val_if_fail (PHOSH_IS_SEARCH_CONTEXT (self), NULL);

  return self->client;
}


GHashTable *
phosh_search_context_get_app_info_hash (PhoshSearchContext *self)
{
  g_return_val_if_fail (PHOSH_IS_SEARCH_CONTEXT (self), NULL);

  return self->app_info_hash;
}
