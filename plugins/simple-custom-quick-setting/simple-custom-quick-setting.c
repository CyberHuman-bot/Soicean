/*
 * Copyright (C) 2024 Tether Operations Limited
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Arun Mani J <arunmani@peartree.to>
 */

#include "plugin-shell.h"
#include "simple-custom-quick-setting.h"

#include <glib/gi18n.h>

/**
 * PhoshSimpleCustomQuickSetting:
 *
 * A simple custom quick setting for demonstration purposes.
 */

struct _PhoshSimpleCustomQuickSetting {
  PhoshQuickSetting        parent;

  PhoshStatusIcon         *info;

  PhoshStatusIcon         *status_icon;
};

G_DEFINE_TYPE (PhoshSimpleCustomQuickSetting, phosh_simple_custom_quick_setting, PHOSH_TYPE_QUICK_SETTING);


static void
on_clicked (PhoshSimpleCustomQuickSetting *self)
{
  gboolean active = phosh_quick_setting_get_active (PHOSH_QUICK_SETTING (self));

  if (active) {
    phosh_status_icon_set_icon_name (self->info, "face-shutmouth-symbolic");
    phosh_status_icon_set_icon_name (self->status_icon, "face-shutmouth-symbolic");
    phosh_status_icon_set_info (self->info, _("I'm Inactive"));
  } else {
    phosh_status_icon_set_icon_name (self->info, "face-smile-big-symbolic");
    phosh_status_icon_set_icon_name (self->status_icon, "face-smile-big-symbolic");
    phosh_status_icon_set_info (self->info, _("I'm Active"));
  }

  phosh_quick_setting_set_active (PHOSH_QUICK_SETTING (self), !active);
}


static void
on_footer_clicked (PhoshSimpleCustomQuickSetting *self)
{
  g_message ("Footer clicked; open settings panel of the plugin");
}


static void
on_shell_ready (PhoshSimpleCustomQuickSetting *self, PhoshShell *shell)
{
  PhoshTopPanel *top_panel;
  guint64 id;

  top_panel = phosh_shell_get_top_panel (shell);
  id = phosh_top_panel_add_status_icon (top_panel,
                                        GTK_WIDGET (self->status_icon),
                                        PHOSH_STATUS_ICON_FLAGS_NONE);
  g_message ("Added status-icon at ID %ld", id);
}

static void
phosh_simple_custom_quick_setting_class_init (PhoshSimpleCustomQuickSettingClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/mobi/phosh/plugins/simple-custom-quick-setting/qs.ui");

  gtk_widget_class_bind_template_child (widget_class, PhoshSimpleCustomQuickSetting, info);
  gtk_widget_class_bind_template_child (widget_class, PhoshSimpleCustomQuickSetting, status_icon);

  gtk_widget_class_bind_template_callback (widget_class, on_clicked);
  gtk_widget_class_bind_template_callback (widget_class, on_footer_clicked);
}


static void
phosh_simple_custom_quick_setting_init (PhoshSimpleCustomQuickSetting *self)
{
  PhoshShell *shell;

  gtk_widget_init_template (GTK_WIDGET (self));

  on_clicked (self);

  shell = phosh_shell_get_default ();
  g_signal_connect_swapped (shell, "ready", G_CALLBACK (on_shell_ready), self);
}
