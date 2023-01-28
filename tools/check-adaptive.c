/*
 * Copyright (C) 2021 Purism SPC
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Author: Guido Günther <agx@sigxcpu.org>
 */

#include "pos-vk-driver.h"
#include "phosh-config.h"
#include "phosh-screenshot-dbus.h"
#include "shell.h"

#include "testlib-full-shell.h"

#define BUS_NAME "org.gnome.Shell.Screenshot"
#define OBJECT_PATH "/org/gnome/Shell/Screenshot"

#define POP_TIMEOUT 50000000

/* TODO: make configurable */
#define OUTDIR "/tmp"


typedef struct _AppDescriptor {
  char     *name;
  char     *exec;

  GKeyFile *keyfile;
  GStrv     groups;
} AppDescriptor;

static AppDescriptor *
app_descriptor_new (void)
{
  return g_new0 (AppDescriptor, 1);
}

static void
app_descriptor_free (AppDescriptor *desc)
{
  if (desc->keyfile)
    g_key_file_unref (desc->keyfile);
  g_strfreev (desc->groups);
  g_free (desc->name);
  g_free (desc->exec);
}

G_DEFINE_AUTOPTR_CLEANUP_FUNC (AppDescriptor, app_descriptor_free);


static gboolean
app_descriptor_goto (AppDescriptor * desc, PosVkDriver *vk, const char *step)
{
  g_autoptr (GError) err = NULL;
  g_auto (GStrv) shortcuts = g_key_file_get_string_list (desc->keyfile,
                                                         step,
                                                         "shortcuts",
                                                         NULL,
                                                         &err);
  if (shortcuts == NULL) {
    g_warning ("Failed to get shortcuts to go to '%s': %s",
               step, err->message);
    return FALSE;
  }

  for (int i = 0; shortcuts[i]; i++) {
    guint           key;
    GdkModifierType modifiers;

    gtk_accelerator_parse (shortcuts[i], &key, &modifiers);

    pos_vk_driver_key_press_gdk (vk, key, modifiers);
    /* TODO: wait a bit */
  }

  return TRUE;
}


static gboolean
app_descriptor_quit (AppDescriptor * desc, PosVkDriver *vk)
{
  guint           key;
  GdkModifierType modifiers;
  g_autoptr (GError) err = NULL;
  g_autofree char *quit = g_key_file_get_string (desc->keyfile,
                                                 "app",
                                                 "quit",
                                                 &err);
  if (quit == NULL) {
    g_warning ("Failed to get shortcut to quit app: %s", err->message);
    return FALSE;
  }

  gtk_accelerator_parse (quit, &key, &modifiers);
  pos_vk_driver_key_press_gdk (vk, key, modifiers);

  return TRUE;
}


static gboolean
take_screenshot (const char *lang, int num, const char *name, const char *what)
{
  g_autoptr (GError) err = NULL;
  g_autoptr (PhoshDBusScreenshot) proxy = NULL;
  g_autofree char *used_name = NULL;
  g_autofree char *dirname = NULL;
  g_autofree char *filename = NULL;
  g_autofree char *path = NULL;
  gboolean success;

  dirname = g_build_filename (OUTDIR, "check-adaptive", name, lang, NULL);
  filename = g_strdup_printf ("screenshot-%.2d-%s.png", num, what);
  path = g_build_filename (dirname, filename, NULL);
  if (g_mkdir_with_parents (dirname, 0755)) {
    g_warning ("Failed to create '%s'", g_strerror (errno));
    return FALSE;
  }
  /* Unlink old screenshot */
  if (g_file_test (path, G_FILE_TEST_EXISTS))
    unlink (path);

  proxy = phosh_dbus_screenshot_proxy_new_for_bus_sync (G_BUS_TYPE_SESSION,
                                                        G_DBUS_PROXY_FLAGS_NONE,
                                                        BUS_NAME,
                                                        OBJECT_PATH,
                                                        NULL,
                                                        &err);
  if (proxy == NULL) {
    g_warning ("Failed to get screenshot proxy: %s", err->message);
    return FALSE;
  }

  success = phosh_dbus_screenshot_call_screenshot_sync (proxy,
                                                        TRUE,
                                                        TRUE,
                                                        path,
                                                        &success,
                                                        &used_name,
                                                        NULL,
                                                        &err);
  if (success == FALSE) {
    g_warning ("Failed to take screenshot: %s", err->message);
    return FALSE;
  }

  g_message ("Screenshot at %s", used_name);
  return TRUE;
}


static void
on_waited (gpointer data)
{
  GMainLoop *loop = data;

  g_assert_nonnull (data);
  g_main_loop_quit (loop);
}


static void
wait_a_bit (GMainLoop *loop, int secs)
{
  g_timeout_add_seconds (secs, (GSourceFunc) on_waited, loop);
  g_main_loop_run (loop);
}


static void
do_settings (void)
{
  g_autoptr (GSettings) settings = g_settings_new ("org.gnome.desktop.interface");

  g_settings_set_boolean (settings, "clock-show-date", FALSE);
  g_settings_set_boolean (settings, "clock-show-weekday", FALSE);
}


static GPid
run_app (const char * const *argv)
{
  g_autoptr (GError) err = NULL;
  GPid pid;

  g_spawn_async (NULL, (char**) argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, &pid, &err);
  g_assert_no_error (err);
  g_assert_true (pid);

  return pid;
}

static PosVkDriver *
get_vk (PhoshTestFullShellFixture *fixture)
{
  g_autoptr (PosVirtualKeyboard) virtual_keyboard = NULL;
  struct zwp_virtual_keyboard_manager_v1 *virtual_keyboard_manager;
  struct wl_seat *seat = phosh_wayland_get_wl_seat (fixture->state->wl);

  virtual_keyboard_manager = phosh_wayland_get_zwp_virtual_keyboard_manager_v1 (fixture->state->wl),
  virtual_keyboard = pos_virtual_keyboard_new (virtual_keyboard_manager, seat);
  return pos_vk_driver_new (virtual_keyboard);
}


static gboolean
take_screenshots (PhoshTestFullShellFixture *fixture, AppDescriptor *desc)
{
  const char *locale = g_getenv ("LANGUAGE");
  g_autoptr (GTimer) timer = g_timer_new ();
  g_autoptr (GMainContext) context = g_main_context_new ();
  g_autoptr (GMainLoop) loop = NULL;
  g_autoptr (PosVkDriver) vk_driver = NULL;
  g_autoptr (GError) err = NULL;
  g_auto (GStrv) argv = NULL;
  GPid pid;

  if (locale == NULL)
    locale = "C";

  /* Wait until compositor and shell are up */
  if (g_async_queue_timeout_pop (fixture->queue, POP_TIMEOUT) == NULL) {
    g_warning ("Failed to start compositor or shell");
    return FALSE;
  }

  do_settings ();
  vk_driver = get_vk (fixture);

  loop = g_main_loop_new (context, FALSE);

  if (g_shell_parse_argv (desc->exec, NULL, &argv, &err) == FALSE) {
    g_critical ("Failed to parse exec line");
    return FALSE;
  }
  
  pid = run_app ((const char *const *)argv);
  /* Give app time to start and close overview */
  wait_a_bit (loop, 2);

  for (int i = 1; desc->groups[i]; i++) {
    const char *step = desc->groups[i];

    app_descriptor_goto (desc, vk_driver, step);
    /* TODO: Make configurable */
    wait_a_bit (loop, 1);
    if (take_screenshot (locale, i, desc->name, step) == FALSE)
      return FALSE;
  }

  app_descriptor_quit (desc, vk_driver);
  wait_a_bit (loop, 1);
  if (kill (pid, SIGTERM) == 0)
    g_warning ("App was still running, you should quit the app");

  g_spawn_close_pid (pid);
  return TRUE;
}


static AppDescriptor *
parse_app_descriptor (const char *path)
{
  g_autoptr (GError) err = NULL;
  g_autoptr (AppDescriptor) desc = app_descriptor_new ();
  GKeyFile *keyfile = g_key_file_new ();
  gboolean success;

  success = g_key_file_load_from_file (keyfile, path, G_KEY_FILE_NONE, &err);
  if (success == FALSE) {
    g_warning ("Failed to load '%s': %s", path, err->message);
    return NULL;
  }

  desc->keyfile = keyfile;
  desc->name = g_key_file_get_string (keyfile, "app", "name", NULL);
  if (desc->name == NULL) {
     g_warning ("Failed to get app name: %s", err->message);
     return NULL;
  }

  desc->exec = g_key_file_get_string (keyfile, "app", "exec", NULL);
  if (desc->exec == NULL) {
     g_warning ("Failed to get app exec: %s", err->message);
     return NULL;
  }

  desc->groups = g_key_file_get_groups (keyfile, NULL);

  return g_steal_pointer (&desc);
}


int
main (int argc, char *argv[])
{
  g_autoptr (GError) err = NULL;
  g_autoptr (PhoshTestFullShellFixtureCfg) cfg = NULL;
  g_autoptr (GOptionContext) opt_context = NULL;
  g_autoptr (AppDescriptor) desc = NULL;
  PhoshTestFullShellFixture fixture;

  opt_context = g_option_context_new ("- app adaptiveness checker");
  g_option_context_set_help_enabled (opt_context, TRUE);
  if (!g_option_context_parse (opt_context, &argc, &argv, &err)) {
    g_warning ("%s", err->message);
    return EXIT_FAILURE;
  }
  textdomain (GETTEXT_PACKAGE);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  bindtextdomain (GETTEXT_PACKAGE, LOCALEDIR);

  if (argc < 2) {
    g_warning ("Missing application descriptor");
    return EXIT_FAILURE;
  }
  desc = parse_app_descriptor (argv[1]);
  if (desc == NULL)
    return EXIT_FAILURE;

  g_setenv ("GSETTINGS_BACKEND", "memory", TRUE);

  cfg = phosh_test_full_shell_fixture_cfg_new (NULL, NULL);
  phosh_test_full_shell_setup (&fixture, cfg);
  take_screenshots (&fixture, desc);
  phosh_test_full_shell_teardown (&fixture, cfg);

  return EXIT_SUCCESS;
}
