/*
 * Copyright (C) 2021 Purism SPC
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <glib-object.h>
#include <gio/gio.h>
#include <gio/gdesktopappinfo.h>

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define PHOSH_TYPE_APP_TRACKER (phosh_app_tracker_get_type ())

G_DECLARE_FINAL_TYPE (PhoshAppTracker, phosh_app_tracker, PHOSH, APP_TRACKER, GObject)

PhoshAppTracker *phosh_app_tracker_new (void);
void phosh_app_tracker_launch_app_info (PhoshAppTracker *self, GAppInfo *info, GdkRectangle *pos);

G_END_DECLS
