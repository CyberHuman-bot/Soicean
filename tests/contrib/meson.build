# Virtual keyboard from phosh-osk-stub:
libpos_vk_sources = files(
  'pos-vk-driver.h',
  'pos-vk-driver.c',
  'pos-virtual-keyboard.h',
  'pos-virtual-keyboard.c',
)

libpos_vk_deps = [
  gio_dep,
  gtk_dep,
  gnome_desktop_dep,
  wayland_client_dep,
  cc.find_library('m', required: false),
  cc.find_library('rt', required: false),
]

libpos_vk_includes = [
  phosh_inc, proto_inc,
]

pos_vk_lib = static_library(
  'pos-xvk',
  libpos_vk_sources,
  dependencies: libpos_vk_deps,
  include_directories: libpos_vk_includes,
  install: false)
