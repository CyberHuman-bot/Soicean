/*
 * Copyright (C) 2018 Purism SPC
 *               2025 Phosh.mobi e.V.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "drag-surface.h"
#include "status-icon.h"

#define PHOSH_TYPE_TOP_PANEL            (phosh_top_panel_get_type ())

G_DECLARE_FINAL_TYPE (PhoshTopPanel, phosh_top_panel, PHOSH, TOP_PANEL, PhoshDragSurface)

guint64  phosh_top_panel_add_status_icon (PhoshTopPanel *self, GtkWidget *child,
                                          PhoshStatusIconFlags flags);
gboolean phosh_top_panel_remove_status_icon_by_id (PhoshTopPanel *self, guint64 child_id);
