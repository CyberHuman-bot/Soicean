/*
 * Copyright (C) 2025 The Phosh Developers
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "system-modal-dialog.h"
#include "toplevel.h"

G_BEGIN_DECLS

#define PHOSH_TYPE_CLOSE_DIALOG phosh_close_dialog_get_type ()
G_DECLARE_FINAL_TYPE (PhoshCloseDialog, phosh_close_dialog, PHOSH, CLOSE_DIALOG,
                      PhoshSystemModalDialog)

GtkWidget *phosh_close_dialog_new (PhoshToplevel *toplevel);
PhoshToplevel *phosh_close_dialog_get_toplevel (PhoshCloseDialog *self);

G_END_DECLS
