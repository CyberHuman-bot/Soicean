/*
 * Copyright (C) 2025 Tether Operations Limited
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <glib-object.h>
#include <glib.h>

#include <search-result-list.h>
#include <search-result-frame.h>

#include "search-client.h"
#include "search-result-meta.h"

G_BEGIN_DECLS

#define PHOSH_TYPE_SEARCH_CONTEXT (phosh_search_context_get_type())
G_DECLARE_FINAL_TYPE (PhoshSearchContext, phosh_search_context, PHOSH, SEARCH_CONTEXT, GObject)

PhoshSearchContext    *phosh_search_context_new (void);
PhoshSearchResultList *phosh_search_context_get_list (PhoshSearchContext *self);
PhoshSearchClient     *phosh_search_context_get_client (PhoshSearchContext *self);
void                   phosh_search_context_set_client (PhoshSearchContext *self,
                                                        PhoshSearchClient *client);
GHashTable            *phosh_search_context_get_app_info_hash (PhoshSearchContext *self);

G_END_DECLS
