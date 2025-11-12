/*
 * Copyright (C) 2025 Phosh.mobi e.V.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#define G_LOG_DOMAIN "phosh-audio-manager"

#include "phosh-config.h"

#include "audio-manager.h"

/* See https://gitlab.freedesktop.org/pipewire/pipewire/-/merge_requests/2352 */
#include <wp/wp.h>
#include <pipewire/pipewire.h>

/**
 * PhoshAudioManager:
 *
 * Manager audio related properties
 */

enum {
  PROP_0,
  PROP_VOLUME_CONTROL,
  PROP_LAST_PROP
};
static GParamSpec *props[PROP_LAST_PROP];

struct _PhoshAudioManager {
  GObject          parent;

  char            *volume_control;

  WpObjectManager *proxy_om;
  WpMetadata      *proxy_metadata;
  WpCore          *client_core;
  GCancellable    *cancel;
};

G_DEFINE_TYPE (PhoshAudioManager, phosh_audio_manager, G_TYPE_OBJECT)


static void
parse_volume_control_name (PhoshAudioManager *self, const char *value)
{
  g_autofree char *name = NULL;
  g_autoptr (WpSpaJson) spa = wp_spa_json_new_from_string (value);

  if (!spa) {
    g_warning ("Failed to parse current volume control");
    return;
  }

  if (!wp_spa_json_is_object (spa)) {
    g_warning ("Volume control data is not an object");
    return;
  }

  if (!wp_spa_json_object_get (spa, "name", "s", &name, NULL)) {
    g_warning ("Volume control can't be parsed");
    return;
  }

  if (g_strcmp0 (self->volume_control, name) == 0)
    return;

  g_free (self->volume_control);
  self->volume_control = g_steal_pointer (&name);
  g_debug ("Volume control changed: %s", self->volume_control);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_VOLUME_CONTROL]);
}


static void
on_metadata_changed (PhoshAudioManager *self,
                     guint32            subject,
                     const char        *key,
                     const char        *type,
                     const char        *value,
                     WpMetadata        *metadata)
{
  g_assert_true (WP_IS_METADATA (metadata));

  g_assert (PHOSH_IS_AUDIO_MANAGER (self));

  if (!g_str_equal (key, "current.role-based.volume.control"))
    return;

  parse_volume_control_name (self, value);
}


static void
on_wp_proxy_object_added (PhoshAudioManager *self, WpMetadata *metadata, WpObjectManager *om)
{
  g_autoptr (WpIterator) iter = NULL;
  g_auto (GValue) val = G_VALUE_INIT;

  g_debug ("WP proxy object added");

  g_assert (PHOSH_IS_AUDIO_MANAGER (self));
  g_assert (WP_IS_METADATA (metadata));

  g_assert (!self->proxy_metadata);
  self->proxy_metadata = WP_METADATA (metadata);

  g_signal_connect_object (self->proxy_metadata,
                           "changed",
                           G_CALLBACK (on_metadata_changed),
                           self,
                           G_CONNECT_SWAPPED);

  /* Fetch initial metadata */
  iter = wp_metadata_new_iterator (self->proxy_metadata, PW_ID_ANY);
  while (wp_iterator_next (iter, &val)) {
    WpMetadataItem *mi;
    const char *key = NULL, *value = NULL;

    mi = g_value_get_boxed (&val);
    key = wp_metadata_item_get_key (mi);
    value = wp_metadata_item_get_value (mi);
    g_debug ("Key: %s, Value: %s", key, value);
    g_value_unset (&val);

    if (g_str_equal (key, "current.role-based.volume.control")) {
      parse_volume_control_name (self, value);
      break;
    }
  }
}


static void
on_wp_proxy_object_removed (PhoshAudioManager *self, WpMetadata *metadata, WpObjectManager *om)
{
  g_debug ("WP proxy object removed");

  g_assert (PHOSH_IS_AUDIO_MANAGER (self));
  g_assert (WP_IS_METADATA (metadata));

  /* TODO: anything else ? */
  self->proxy_metadata = NULL;
}


static void
on_client_disconnected (PhoshAudioManager *self, WpCore *core)
{
  g_warning ("Wireplubmer core disconnected");
  /* TDOO: what now ? */
}


static void
on_core_connected (GObject *source_object, GAsyncResult * res, gpointer data)
{
  WpObject *core = WP_OBJECT (source_object);
  PhoshAudioManager *self = PHOSH_AUDIO_MANAGER (data);
  g_autoptr (GError) error = NULL;
  gboolean success;

  g_assert (PHOSH_IS_AUDIO_MANAGER (self));
  g_assert (WP_IS_OBJECT (core));

  success = wp_object_activate_finish (core, res, &error);
  if (!success) {
    g_critical ("Failed to init WP core: %s", error->message);
    return;
  }

  g_signal_connect_swapped (self->client_core,
                            "disconnected",
                            G_CALLBACK (on_client_disconnected),
                            self);

  g_debug ("WP core initialized");
  g_object_connect (self->proxy_om,
                    "swapped-object-signal::object_added", on_wp_proxy_object_added, self,
                    "swapped-object-signal::object-removed", on_wp_proxy_object_removed,  self,
                    NULL);
  wp_object_manager_add_interest (self->proxy_om,
                                  WP_TYPE_METADATA,
				  WP_CONSTRAINT_TYPE_PW_GLOBAL_PROPERTY,
                                  "metadata.name", "=s", "default",
				  NULL);
  wp_object_manager_request_object_features (self->proxy_om,
					     WP_TYPE_METADATA,
                                             /* TODO: can we request less */
					     WP_OBJECT_FEATURES_ALL);
  wp_core_install_object_manager (self->client_core, self->proxy_om);
}


static void
phosh_audio_manager_get_property (GObject    *object,
                                  guint       property_id,
                                  GValue     *value,
                                  GParamSpec *pspec)
{
  PhoshAudioManager *self = PHOSH_AUDIO_MANAGER (object);

  switch (property_id) {
  case PROP_VOLUME_CONTROL:
    g_value_set_string (value, self->volume_control);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
    break;
  }
}


static void
phosh_audio_manager_finalize (GObject *object)
{
  PhoshAudioManager *self = PHOSH_AUDIO_MANAGER (object);

  g_cancellable_cancel (self->cancel);
  g_clear_object (&self->cancel);
  g_clear_object (&self->proxy_metadata);
  g_clear_object (&self->proxy_om);
  g_clear_object (&self->client_core);
  g_clear_pointer (&self->volume_control, g_free);

  G_OBJECT_CLASS (phosh_audio_manager_parent_class)->finalize (object);
}


static void
phosh_audio_manager_class_init (PhoshAudioManagerClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->get_property = phosh_audio_manager_get_property;
  object_class->finalize = phosh_audio_manager_finalize;

  props[PROP_VOLUME_CONTROL] =
    g_param_spec_string ("volume-control", "", "",
                         NULL,
                         G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY);

  g_object_class_install_properties (object_class, PROP_LAST_PROP, props);
}


static void
phosh_audio_manager_init (PhoshAudioManager *self)
{
  wp_init (WP_INIT_PIPEWIRE | WP_INIT_SPA_TYPES);

  g_debug ("Setting up WirePlumber proxies");

  self->cancel = g_cancellable_new ();
  self->client_core = wp_core_new (NULL, NULL, NULL);
  self->proxy_om = wp_object_manager_new ();

  wp_object_activate (WP_OBJECT (self->client_core),
		      WP_CORE_FEATURE_CONNECTED,
		      self->cancel,
		      on_core_connected,
		      self);
}


PhoshAudioManager *
phosh_audio_manager_get_default (void)
{
  static PhoshAudioManager *instance;

  if (instance == NULL) {
    instance = g_object_new (PHOSH_TYPE_AUDIO_MANAGER, NULL);
    g_object_add_weak_pointer (G_OBJECT (instance), (gpointer *) &instance);
  }

  return instance;
}


const char *
phosh_audio_manager_get_volume_control (PhoshAudioManager *self)
{
  g_return_val_if_fail (PHOSH_IS_AUDIO_MANAGER (self), NULL);

  return self->volume_control;
}
