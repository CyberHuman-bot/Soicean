/*
 * Copyright © 2020 Zander Brown
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Authors: Zander Brown <zbrown@gnome.org>
 *          Gotam Gorabh <gautamy672@gmail.com>
 */

#define G_LOG_DOMAIN "phosh-search-result-frame"

#include "config.h"

#include "search-result-frame.h"
#include "search-result-source.h"
#include "search-result-content.h"

#include <glib/gi18n-lib.h>


/**
 * PhoshSearchResultFrame:
 *
 * A frame containing one or more #PhoshSearchResultContent
 *
 * A #PhoshSearchResultFrame is the view of the #PhoshSearchResultSource model
 * containing a #PhoshSearchResultContent for each of a
 * #PhoshSearchResultSource's #PhoshSearchResults
 */

struct _PhoshSearchResultFrame {
  GtkListBoxRow            parent;

  PhoshSearchResultSource *source;

  GBinding                *bind_name;
  GBinding                *bind_icon;
  GBinding                *bind_extra;

  GtkWidget               *items;
  GtkWidget               *name_lbl;
  GtkWidget               *extra_lbl;
  GtkWidget               *icon_img;
};
typedef struct _PhoshSearchResultFrame PhoshSearchResultFrame;


G_DEFINE_TYPE (PhoshSearchResultFrame, phosh_search_result_frame, GTK_TYPE_LIST_BOX_ROW)


static void
phosh_search_result_frame_dispose (GObject *object)
{
  PhoshSearchResultFrame *self = PHOSH_SEARCH_RESULT_FRAME (object);

  /* Don't clear bindings, they are unref'd automatically */

  g_clear_object (&self->source);

  G_OBJECT_CLASS (phosh_search_result_frame_parent_class)->dispose (object);
}


static void
result_activated (GObject *source, GAsyncResult *result, gpointer user_data)
{
  g_autoptr (GError) error = NULL;
  gboolean success;

  success = phosh_search_client_activate_result_finish (PHOSH_SEARCH_CLIENT (source), result, &error);

  if (!success)
    g_warning ("Failed to activate result: %s", error->message);
}


static void
item_activated (GtkListBox             *list,
                GtkListBoxRow          *row,
                PhoshSearchResultFrame *self)
{
  PhoshSearchResultContent *result_content = PHOSH_SEARCH_RESULT_CONTENT (row);
  PhoshSearchResult *result = phosh_search_result_content_get_result (result_content);
  PhoshSearchClient *client = PHOSH_SEARCH_CLIENT (g_object_get_data (G_OBJECT (self), "client"));

  g_return_if_fail (PHOSH_IS_SEARCH_RESULT_FRAME (self));
  g_return_if_fail (PHOSH_IS_SEARCH_RESULT_CONTENT (row));
  g_return_if_fail (PHOSH_IS_SEARCH_CLIENT (client));

  phosh_search_client_activate_result (client,
                                       phosh_search_result_source_get_id (self->source),
                                       phosh_search_result_get_id (result),
                                       result_activated,
                                       NULL);
}


static void
phosh_search_result_frame_class_init (PhoshSearchResultFrameClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = phosh_search_result_frame_dispose;

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/mobi/phosh/ui/search-result-frame.ui");
  gtk_widget_class_bind_template_child (widget_class, PhoshSearchResultFrame, items);
  gtk_widget_class_bind_template_child (widget_class, PhoshSearchResultFrame, name_lbl);
  gtk_widget_class_bind_template_child (widget_class, PhoshSearchResultFrame, extra_lbl);
  gtk_widget_class_bind_template_child (widget_class, PhoshSearchResultFrame, icon_img);

  gtk_widget_class_bind_template_callback (widget_class, item_activated);

  gtk_widget_class_set_css_name (widget_class, "phosh-search-result-frame");
}


static void
phosh_search_result_frame_init (PhoshSearchResultFrame *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
}

/**
 * phosh_search_result_frame_new:
 *
 * Create a #PhoshSearchResultFrame, use
 * phosh_search_result_frame_bind_source() to populate it
 *
 * Returns: (transfer floating): a new #PhoshSearchResultFrame
 */
GtkWidget *
phosh_search_result_frame_new (void)
{
  return g_object_new (PHOSH_TYPE_SEARCH_RESULT_FRAME, NULL);
}


GtkWidget *
phosh_search_result_frame_new_from_client (PhoshSearchClient *client)
{
  GtkWidget *frame;

  g_return_val_if_fail (PHOSH_IS_SEARCH_CLIENT (client), NULL);

  frame = phosh_search_result_frame_new ();
  g_object_set_data (G_OBJECT (frame), "client", PHOSH_SEARCH_CLIENT (client));

  return frame;
}


GtkWidget *
phosh_search_result_frame_new_from_source (PhoshSearchResultSource *source,
                                           PhoshSearchClient       *client)
{
  GtkWidget *frame;

  g_return_val_if_fail (PHOSH_IS_SEARCH_RESULT_SOURCE (source), NULL);

  frame = phosh_search_result_frame_new_from_client (client);

  phosh_search_result_frame_bind_source (PHOSH_SEARCH_RESULT_FRAME (frame), source);

  return frame;
}


static GtkWidget *
create_row (gpointer item, gpointer data)
{
  PhoshSearchResult *result = item;

  return phosh_search_result_content_new (result);
}


static gboolean
set_name (GBinding     *binding,
          const GValue *from_value,
          GValue       *to_value,
          gpointer      user_data)
{
  GAppInfo *info = g_value_get_object (from_value);

  g_value_set_string (to_value, g_app_info_get_name (info));

  return TRUE;
}


static gboolean
set_extra (GBinding     *binding,
           const GValue *from_value,
           GValue       *to_value,
           gpointer      user_data)
{
  PhoshSearchResultFrame *self = user_data;
  guint total = g_value_get_uint (from_value);
  char *extra = NULL;
  int n = total - g_list_model_get_n_items (G_LIST_MODEL (self->source));

  if (n > 0) {
    extra = g_strdup_printf (_("%i more"), n);

    g_value_take_string (to_value, extra);
    gtk_widget_set_visible (self->extra_lbl, TRUE);
  } else {
    g_value_set_string (to_value, NULL);
    gtk_widget_set_visible (self->extra_lbl, FALSE);
  }

  return TRUE;
}


static gboolean
set_icon (GBinding     *binding,
          const GValue *from_value,
          GValue       *to_value,
          gpointer      user_data)
{
  GAppInfo *info = g_value_get_object (from_value);

  g_value_set_object (to_value, g_app_info_get_icon (info));

  return TRUE;
}

/**
 * phosh_search_result_frame_bind_source:
 * @self: the #PhoshSearchResultFrame
 * @source: the #PhoshSearchResultSource to bind to
 *
 * Bind @self to a #PhoshSearchResultSource, note @self can be reused for
 * different #PhoshSearchResultSources
 */
void
phosh_search_result_frame_bind_source (PhoshSearchResultFrame  *self,
                                       PhoshSearchResultSource *source)
{
  g_return_if_fail (PHOSH_IS_SEARCH_RESULT_FRAME (self));
  g_return_if_fail (PHOSH_IS_SEARCH_RESULT_SOURCE (source));

  g_clear_object (&self->bind_name);
  g_clear_object (&self->bind_icon);
  g_clear_object (&self->bind_extra);

  g_set_object (&self->source, source);

  gtk_list_box_bind_model (GTK_LIST_BOX (self->items),
                           G_LIST_MODEL (source),
                           create_row,
                           self,
                           NULL);

  /* Bind to the new one */
  self->bind_name = g_object_bind_property_full (source,         "app-info",
                                                 self->name_lbl, "label",
                                                 G_BINDING_SYNC_CREATE,
                                                 set_name,
                                                 NULL,
                                                 self,
                                                 NULL);

  self->bind_extra = g_object_bind_property_full (source,          "total-results",
                                                  self->extra_lbl, "label",
                                                  G_BINDING_SYNC_CREATE,
                                                  set_extra,
                                                  NULL,
                                                  self,
                                                  NULL);

  self->bind_icon = g_object_bind_property_full (source,         "app-info",
                                                 self->icon_img, "gicon",
                                                 G_BINDING_SYNC_CREATE,
                                                 set_icon,
                                                 NULL,
                                                 self,
                                                 NULL);
}
