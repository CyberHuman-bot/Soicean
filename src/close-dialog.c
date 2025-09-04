/*
 * Copyright (C) 2025 Tether Operations Limited
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Arun Mani J <arun.mani@tether.to>
 */

#include "close-dialog.h"
#include "phosh-config.h"
#include "toplevel.h"

/**
 * PhoshCloseDialog:
 *
 * A dialog to show when an application is not responding.
 *
 * Emits [signal@PhoshCloseDialog::wait] when user chooses to wait and
 * [signal@PhoshCloseDialog::quit] when user chooses to force quit the application.
 */

enum {
  PROP_0,
  PROP_TOPLEVEL,
  PROP_LAST_PROP,
};
static GParamSpec *props[PROP_LAST_PROP];

enum {
  WAIT,
  QUIT,
  N_SIGNALS,
};
static guint signals[N_SIGNALS];

struct _PhoshCloseDialog {
  PhoshSystemModalDialog parent;

  PhoshToplevel *toplevel;
};

G_DEFINE_TYPE (PhoshCloseDialog, phosh_close_dialog, PHOSH_TYPE_SYSTEM_MODAL_DIALOG)


static void
phosh_close_dialog_set_property (GObject     *object,
                                 guint        property_id,
                                 const GValue *value,
                                 GParamSpec   *pspec) {
  PhoshCloseDialog *self = PHOSH_CLOSE_DIALOG (object);

  switch (property_id) {
  case PROP_TOPLEVEL:
    self->toplevel = g_value_get_object (value);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, property_id, pspec);
  }
}


static void
phosh_close_dialog_constructed (GObject *object)
{
  PhoshCloseDialog *self = PHOSH_CLOSE_DIALOG (object);
  const char *toplevel_title;
  g_autofree char *title = NULL;

  G_OBJECT_CLASS (phosh_close_dialog_parent_class)->constructed (object);

  toplevel_title = phosh_toplevel_get_title (self->toplevel);
  title = g_strdup_printf (_("%s is not responding"), toplevel_title);
  phosh_system_modal_dialog_set_title (PHOSH_SYSTEM_MODAL_DIALOG (self), title);
}


static void
on_quit_clicked (PhoshCloseDialog *self)
{
  g_signal_emit (self, signals[QUIT], 0);
}


static void
on_wait_clicked (PhoshCloseDialog *self)
{
  g_signal_emit (self, signals[WAIT], 0);
}


static void
phosh_close_dialog_class_init (PhoshCloseDialogClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->set_property = phosh_close_dialog_set_property;
  object_class->constructed = phosh_close_dialog_constructed;

  /**
   * PhoshCloseDialog:toplevel:
   *
   * The toplevel for which dialog is shown.
   */
   props[PROP_TOPLEVEL] =
     g_param_spec_object ("toplevel", "", "",
                          PHOSH_TYPE_TOPLEVEL,
                          G_PARAM_WRITABLE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);

   g_object_class_install_properties (object_class, PROP_LAST_PROP, props);

   signals[WAIT] = g_signal_new ("wait",
                                 G_OBJECT_CLASS_TYPE (object_class),
                                 G_SIGNAL_RUN_LAST,
                                 0, NULL, NULL, NULL, G_TYPE_NONE, 0);
   signals[QUIT] = g_signal_new ("quit",
                                 G_OBJECT_CLASS_TYPE (object_class),
                                 G_SIGNAL_RUN_LAST,
                                 0, NULL, NULL, NULL, G_TYPE_NONE, 0);

  gtk_widget_class_set_template_from_resource (widget_class, "/mobi/phosh/ui/close-dialog.ui");

  gtk_widget_class_bind_template_callback (widget_class, on_quit_clicked);
  gtk_widget_class_bind_template_callback (widget_class, on_wait_clicked);
}


static void
phosh_close_dialog_init (PhoshCloseDialog *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
}


GtkWidget *
phosh_close_dialog_new (PhoshToplevel *toplevel)
{
  return g_object_new (PHOSH_TYPE_CLOSE_DIALOG, "toplevel", toplevel, NULL);
}


PhoshToplevel *
phosh_close_dialog_get_toplevel (PhoshCloseDialog *self)
{
  g_return_val_if_fail (PHOSH_IS_CLOSE_DIALOG (self), NULL);

  return self->toplevel;
}
