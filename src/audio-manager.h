/*
 * Copyright (C) 2025 Phosh.mobi e.V.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <glib-object.h>

G_BEGIN_DECLS

#define PHOSH_TYPE_AUDIO_MANAGER (phosh_audio_manager_get_type ())

G_DECLARE_FINAL_TYPE (PhoshAudioManager, phosh_audio_manager, PHOSH, AUDIO_MANAGER, GObject)

PhoshAudioManager *phosh_audio_manager_get_default (void);
const char *       phosh_audio_manager_get_volume_control (PhoshAudioManager *self);

G_END_DECLS
