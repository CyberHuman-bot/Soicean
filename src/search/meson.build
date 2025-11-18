phosh_search_sources = [
  'search/search-client.c',
  'search/search-client.h',
  'search/search-result.c',
  'search/search-result.h',
  'search/search-result-content.c',
  'search/search-result-content.h',
  'search/search-result-frame.c',
  'search/search-result-frame.h',
  'search/search-result-list.c',
  'search/search-result-list.h',
  'search/search-result-meta.c',
  'search/search-result-meta.h',
  'search/search-result-source.c',
  'search/search-result-source.h',
  'search/search-source.c',
  'search/search-source.h',
]

phoshsearch_sources = [
  'search-client.c',
  'search-client.h',
  'search-result-meta.c',
  'search-result-meta.h',
  'search-source.c',
  'search-source.h',
  generated_dbus_sources,
  generated_dbus_headers,
]

phosh_search_deps = [gio_dep, gio_unix_dep, dependency('gdk-pixbuf-2.0')]

phosh_search_lib = static_library(
  'phoshsearch',
  phoshsearch_sources,
  include_directories: [root_inc, dbus_inc],
  dependencies: phosh_search_deps,
  install_dir: pkglibdir,
  install: false,
)
phosh_search_inc = include_directories('.')

phosh_search_dep = declare_dependency(
  sources: generated_dbus_sources + generated_dbus_headers,
  include_directories: [dbus_inc, phosh_search_inc],
  link_with: phosh_search_lib,
  dependencies: phosh_search_deps,
)
