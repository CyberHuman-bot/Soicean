/*
 * Copyright (C) 2021 Purism SPC
 *               2025 Phosh.mobi e.V.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "layersurface.h"

G_BEGIN_DECLS

#define PHOSH_TYPE_DRAG_SURFACE (phosh_drag_surface_get_type ())

G_DECLARE_DERIVABLE_TYPE (PhoshDragSurface, phosh_drag_surface, PHOSH, DRAG_SURFACE, PhoshLayerSurface)

/**
 * PhoshDragSurfaceClass:
 * @parent_class: The parent class
 * @dragged: invoked when a surface is being dragged
 */
struct _PhoshDragSurfaceClass {
  PhoshLayerSurfaceClass parent_class;

  void                   (*dragged) (PhoshDragSurface *self, int margin);
};

G_END_DECLS
