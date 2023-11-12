# Virtual keyboard from phosh-osk-stub:
libpos_vk_sources = files(
  'pos-vk-driver.h',
  'pos-vk-driver.c',
  'pos-virtual-keyboard.h',
  'pos-virtual-keyboard.c',
)

# TODO: Fix this in phosh-osk-stub:
libpos_vk_cflags = [
  '-DTEST_DATA_DIR="@0@/../data"'.format(meson.current_source_dir()),
]

libpos_vk_deps = [
  gio_dep,
  gtk_dep,
  gnome_desktop_dep,
  wayland_client_dep,
  cc.find_library('m', required: false),
  cc.find_library('rt', required: false),
]

libpos_vk_inc = include_directories('.')

libpos_vk_includes = [
  phosh_inc, proto_inc,
]

libpos_vk = static_library(
  'pos-xvk',
  libpos_vk_sources,
  c_args: libpos_vk_cflags,
  dependencies: libpos_vk_deps,
  include_directories: libpos_vk_includes,
  install: false)

libpos_vk_dep = declare_dependency(
  include_directories: libpos_vk_inc,
  link_with: libpos_vk,
)
