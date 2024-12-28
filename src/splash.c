/*
 * Copyright (C) 2021 Purism SPC
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#define G_LOG_DOMAIN "phosh-splash"

#include "phosh-config.h"

#include "animation.h"
#include "shell.h"
#include "splash.h"

#define PHOSH_APP_UNKNOWN_ICON "app-icon-unknown"

/**
 * PhoshSplash:
 *
 * A splash screen
 *
 * The #PhoshSplash is a splash screen used to indicate application
 * startup.
 */

enum {
  PROP_0,
  PROP_APP_INFO,
  PROP_PREFER_DARK,
  PROP_BUTTON_RECT,
  PROP_LAST_PROP,
};
static GParamSpec *props[PROP_LAST_PROP];


enum {
  CLOSED,
  N_SIGNALS
};
static guint signals[N_SIGNALS] = { 0 };


typedef struct {
  struct zwlr_layer_shell_v1 *layer_shell;

  GAppInfo                   *info;
  GtkWidget                  *box;
  GIcon                      *icon;
  GtkWidget                  *img_app;
  GtkWidget                  *revealer;
  gboolean                    prefer_dark;

  PhoshAnimation             *fadeout;

  PhoshAnimation             *zoom;
  GdkRectangle                button_rect;
  int                         max_width, max_height;
} PhoshSplashPrivate;

G_DEFINE_TYPE_WITH_PRIVATE (PhoshSplash, phosh_splash, PHOSH_TYPE_LAYER_SURFACE);

#define ICON_MAX_SIZE 192
#define ICON_MIN_SIZE 64

static void
zoom_value_cb (double value, PhoshSplash *self)
{
  PhoshSplashPrivate *priv = phosh_splash_get_instance_private (self);
  int top, right, bottom, left, icon_size;

  top = (1.0 - value) * (priv->button_rect.y);
  left = (1.0 - value) * priv->button_rect.x;
  right = (1.0 - value) * (priv->max_width - priv->button_rect.x - priv->button_rect.width);
  bottom = (1.0 - value) * (priv->max_height - priv->button_rect.y - priv->button_rect.height);

  phosh_layer_surface_set_margins (PHOSH_LAYER_SURFACE (self), top, right, bottom, left);
  phosh_layer_surface_wl_surface_commit (PHOSH_LAYER_SURFACE (self));

  icon_size = (ICON_MAX_SIZE - ICON_MIN_SIZE) * value + ICON_MIN_SIZE;
  gtk_image_set_pixel_size (GTK_IMAGE (priv->img_app), icon_size);
}


static void
zoom_done_cb (PhoshSplash *self)
{
  PhoshSplashPrivate *priv = phosh_splash_get_instance_private (self);

  g_clear_pointer (&priv->zoom, phosh_animation_unref);

  phosh_layer_surface_set_margins (PHOSH_LAYER_SURFACE (self), 0, 0, 0, 0);
  gtk_revealer_set_reveal_child (GTK_REVEALER (priv->revealer), TRUE);
}


static void
set_style (PhoshSplash *self, gboolean prefer_dark)
{
  PhoshSplashPrivate *priv = phosh_splash_get_instance_private (self);
  GtkStyleContext    *context;

  priv->prefer_dark = prefer_dark;

  context = gtk_widget_get_style_context (GTK_WIDGET (self));
  if (prefer_dark) {
    gtk_style_context_add_class (context, "dark");
    gtk_style_context_remove_class (context, "light");
  } else {
    gtk_style_context_add_class (context, "light");
    gtk_style_context_remove_class (context, "dark");
  }
}


static void
phosh_splash_set_property (GObject      *obj,
                           guint         prop_id,
                           const GValue *value,
                           GParamSpec   *pspec)
{
  PhoshSplash *self = PHOSH_SPLASH (obj);
  PhoshSplashPrivate *priv = phosh_splash_get_instance_private (self);

  switch (prop_id) {
  case PROP_APP_INFO:
    g_set_object (&priv->info, g_value_get_object (value));
    break;
  case PROP_PREFER_DARK:
    set_style (self, g_value_get_boolean (value));
    break;
  case PROP_BUTTON_RECT:
    priv->button_rect = *(GdkRectangle *)g_value_get_boxed (value);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (obj, prop_id, pspec);
    break;
  }
}


static void
phosh_splash_get_property (GObject    *obj,
                           guint       prop_id,
                           GValue     *value,
                           GParamSpec *pspec)
{
  PhoshSplash *self = PHOSH_SPLASH (obj);
  PhoshSplashPrivate *priv = phosh_splash_get_instance_private (self);

  switch (prop_id) {
  case PROP_APP_INFO:
    g_value_set_object (value, priv->info);
    break;
  case PROP_PREFER_DARK:
    g_value_set_boolean (value, priv->prefer_dark);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (obj, prop_id, pspec);
    break;
  }
}


static void
phosh_splash_dispose (GObject *obj)
{
  PhoshSplash *self = PHOSH_SPLASH (obj);
  PhoshSplashPrivate *priv = phosh_splash_get_instance_private (self);

  g_clear_pointer (&priv->zoom, phosh_animation_unref);
  g_clear_pointer (&priv->fadeout, phosh_animation_unref);
  g_clear_object (&priv->info);

  G_OBJECT_CLASS (phosh_splash_parent_class)->dispose (obj);
}


static void
phosh_splash_constructed (GObject *object)
{
  PhoshSplash *self = PHOSH_SPLASH (object);
  PhoshWayland *wl = phosh_wayland_get_default ();
  PhoshSplashPrivate *priv = phosh_splash_get_instance_private (self);
  PhoshMonitor *monitor;
  int margin_right = 0, margin_bottom = 0;

  monitor = phosh_shell_get_primary_monitor (phosh_shell_get_default ());
  priv->max_width = monitor->logical.width;
  priv->max_height = monitor->logical.height - PHOSH_TOP_BAR_HEIGHT - PHOSH_HOME_BAR_HEIGHT;

  /* Without a button rect assume center or screen */
  if (priv->button_rect.x == 0 && priv->button_rect.y == 0) {
    priv->button_rect.width = ICON_MIN_SIZE;
    priv->button_rect.height = ICON_MIN_SIZE;
    priv->button_rect.x = (priv->max_width - ICON_MIN_SIZE) / 2;
    priv->button_rect.y = (priv->max_height - ICON_MIN_SIZE) / 2;
  }

  margin_right = priv->max_width - priv->button_rect.x - priv->button_rect.width;
  margin_bottom = priv->max_height - priv->button_rect.y - priv->button_rect.height;

  g_debug ("New splash for %s, %d,%d,%d,%d", g_app_info_get_id (priv->info),
           priv->button_rect.y, margin_right, margin_bottom, priv->button_rect.x);
  g_object_set (PHOSH_LAYER_SURFACE (self),
                "layer-shell", phosh_wayland_get_zwlr_layer_shell_v1 (wl),
                "wl-output", phosh_monitor_get_wl_output (monitor),
                "anchor", ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
                          ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
                          ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
                          ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT,
                "margin-top", priv->button_rect.y,
                "margin-bottom", margin_bottom,
                "margin-left", priv->button_rect.x,
                "margin-right", margin_right,
                "layer", ZWLR_LAYER_SHELL_V1_LAYER_TOP,
                "kbd-interactivity", TRUE,
                "exclusive-zone", -1,
                "namespace", "phosh splash",
                NULL);

  priv->zoom = phosh_animation_new (GTK_WIDGET (self),
                                    0.0,
                                    1.0,
                                    200 * PHOSH_ANIMATION_SLOWDOWN,
                                    PHOSH_ANIMATION_TYPE_EASE_OUT_QUINTIC,
                                    (PhoshAnimationValueCallback) zoom_value_cb,
                                    (PhoshAnimationDoneCallback) zoom_done_cb,
                                    self);

  G_OBJECT_CLASS (phosh_splash_parent_class)->constructed (object);
}


static gboolean
phosh_splash_key_press_event (GtkWidget *self, GdkEventKey *event)
{
  gboolean handled = FALSE;

  g_return_val_if_fail (PHOSH_IS_SPLASH (self), FALSE);

  switch (event->keyval) {
  case GDK_KEY_Escape:
    g_signal_emit (self, signals[CLOSED], 0);
    handled = TRUE;
    break;
  default:
    /* nothing to do */
    break;
  }

  return handled;
}


static void
phosh_splash_show (GtkWidget *widget)
{
  PhoshSplash *self = PHOSH_SPLASH (widget);
  PhoshSplashPrivate *priv = phosh_splash_get_instance_private (self);
  GIcon *icon;

  icon = g_app_info_get_icon (priv->info);
  if (G_UNLIKELY (icon == NULL)) {
    gtk_image_set_from_icon_name (GTK_IMAGE (priv->img_app),
                                  PHOSH_APP_UNKNOWN_ICON,
                                  -1);
  } else {
    gtk_image_set_from_gicon (GTK_IMAGE (priv->img_app), icon, -1);
  }

  GTK_WIDGET_CLASS (phosh_splash_parent_class)->show (widget);

  phosh_animation_start (priv->zoom);
}


static void
phosh_splash_class_init (PhoshSplashClass *klass)
{
  GObjectClass *object_class = (GObjectClass *)klass;
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->get_property = phosh_splash_get_property;
  object_class->set_property = phosh_splash_set_property;
  object_class->constructed = phosh_splash_constructed;
  object_class->dispose = phosh_splash_dispose;
  widget_class->show = phosh_splash_show;
  widget_class->key_press_event = phosh_splash_key_press_event;

  /**
   * PhoshSplash:app:
   *
   * The appinfo this splash is for
   */
  props[PROP_APP_INFO] = g_param_spec_object ("app",
                                              "",
                                              "",
                                              G_TYPE_DESKTOP_APP_INFO,
                                              G_PARAM_CONSTRUCT_ONLY |
                                              G_PARAM_READWRITE |
                                              G_PARAM_STATIC_STRINGS);
  /**
   * PhoshSplash:prefer-dark:
   *
   * Whether the splash should prefer dark theming
   */
  props[PROP_PREFER_DARK] = g_param_spec_boolean ("prefer-dark",
                                                  "",
                                                  "",
                                                  FALSE,
                                                  G_PARAM_CONSTRUCT_ONLY |
                                                  G_PARAM_READWRITE |
                                                  G_PARAM_STATIC_STRINGS);

  /**
   * PhoshSplash:button-rect:
   *
   * The size and position on the primary display of the button that
   * activated this splash.
   */
  props[PROP_BUTTON_RECT] = g_param_spec_boxed ("button-rect", "", "",
                                                GDK_TYPE_RECTANGLE,
                                                G_PARAM_CONSTRUCT_ONLY |
                                                G_PARAM_WRITABLE |
                                                G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, PROP_LAST_PROP, props);

  /**
   * PhoshSplay:closed:
   *
   * The splash should be closed
   */
  signals[CLOSED] = g_signal_new ("closed",
                                  G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST, 0, NULL, NULL,
                                  NULL, G_TYPE_NONE, 0);

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/mobi/phosh/ui/splash.ui");
  gtk_widget_class_bind_template_child_private (widget_class, PhoshSplash, box);
  gtk_widget_class_bind_template_child_private (widget_class, PhoshSplash, img_app);
  gtk_widget_class_bind_template_child_private (widget_class, PhoshSplash, revealer);

  gtk_widget_class_set_css_name (widget_class, "phosh-splash");
}


static void
phosh_splash_init (PhoshSplash *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
}


GtkWidget *
phosh_splash_new (GDesktopAppInfo *app, gboolean prefer_dark, GdkRectangle *button_rect)
{
  return g_object_new (PHOSH_TYPE_SPLASH,
                       "app", app,
                       "prefer-dark", prefer_dark,
                       "button-rect", button_rect,
                       NULL);
}


static void
fadeout_value_cb (double value, PhoshSplash *self)
{
  phosh_layer_surface_set_alpha (PHOSH_LAYER_SURFACE (self), 1.0 - value);
}


static void
fadeout_done_cb (PhoshSplash *self)
{
  PhoshSplashPrivate *priv = phosh_splash_get_instance_private (self);

  g_clear_pointer (&priv->fadeout, phosh_animation_unref);

  gtk_widget_destroy (GTK_WIDGET (self));
}


void
phosh_splash_hide (PhoshSplash *self)
{
  PhoshSplashPrivate *priv;

  g_return_if_fail (PHOSH_IS_SPLASH (self));
  priv = phosh_splash_get_instance_private (self);

  if (!phosh_layer_surface_has_alpha (PHOSH_LAYER_SURFACE (self))) {
    gtk_widget_destroy (GTK_WIDGET (self));
    return;
  }

  priv->fadeout = phosh_animation_new (GTK_WIDGET (self),
                                       0.0,
                                       1.0,
                                       200 * PHOSH_ANIMATION_SLOWDOWN,
                                       PHOSH_ANIMATION_TYPE_EASE_IN_QUINTIC,
                                       (PhoshAnimationValueCallback) fadeout_value_cb,
                                       (PhoshAnimationDoneCallback) fadeout_done_cb,
                                       self);
  gtk_revealer_set_reveal_child (GTK_REVEALER (priv->revealer), FALSE);
  phosh_animation_start (priv->fadeout);
}
