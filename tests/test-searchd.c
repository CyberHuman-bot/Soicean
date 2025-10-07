/*
 * Copyright © 2025 Tether Operations Limited
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Gotam Gorabh <gautamy672@gmail.com>
 */

#include "searchd/searchd-priv.h"
#include <glib.h>

static void
test_phosh_searchd_extract_result_ids (void)
{
  GVariantBuilder outer;
  GVariantBuilder dict;
  GVariant *results;
  GStrv ids;

  /* --- Case 1: two dicts with id --- */
  g_variant_builder_init (&outer, G_VARIANT_TYPE ("aa{sv}"));

  g_variant_builder_init (&dict, G_VARIANT_TYPE ("a{sv}"));
  g_variant_builder_add (&dict, "{sv}", "id", g_variant_new_string ("foo"));
  g_variant_builder_add_value (&outer, g_variant_builder_end (&dict));

  g_variant_builder_init (&dict, G_VARIANT_TYPE ("a{sv}"));
  g_variant_builder_add (&dict, "{sv}", "id", g_variant_new_string ("bar"));
  g_variant_builder_add_value (&outer, g_variant_builder_end (&dict));

  results = g_variant_builder_end (&outer);

  ids = extract_result_ids (results);
  g_assert_nonnull (ids);
  g_assert_cmpstr (ids[0], ==, "foo");
  g_assert_cmpstr (ids[1], ==, "bar");
  g_assert_null (ids[2]);
  g_strfreev (ids);
  g_variant_unref (results);

  /* --- Case 2: dict without id --- */
  g_variant_builder_init (&outer, G_VARIANT_TYPE ("aa{sv}"));

  g_variant_builder_init (&dict, G_VARIANT_TYPE ("a{sv}"));
  g_variant_builder_add (&dict, "{sv}", "name", g_variant_new_string ("baz"));
  g_variant_builder_add_value (&outer, g_variant_builder_end (&dict));

  results = g_variant_builder_end (&outer);

  ids = extract_result_ids (results);
  g_assert_nonnull (ids);
  g_assert_null (ids[0]);
  g_strfreev (ids);
  g_variant_unref (results);

  /* --- Case 3: empty array --- */
  g_variant_builder_init (&outer, G_VARIANT_TYPE ("aa{sv}"));
  results = g_variant_builder_end (&outer);

  ids = extract_result_ids (results);
  g_assert_nonnull (ids);
  g_assert_null (ids[0]);
  g_strfreev (ids);
  g_variant_unref (results);

  /* --- Case 4: NULL input --- */
  ids = extract_result_ids (NULL);
  g_assert_null (ids);
}


int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/phosh/searchd/extract_result_ids", test_phosh_searchd_extract_result_ids);

  return g_test_run ();
}
