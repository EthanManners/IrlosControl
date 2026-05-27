shared_library(
  'irlos-control',
  ['plugin.cpp', 'obs_handlers.cpp'],
  include_directories : [libobs_inc_dep],
  dependencies : [
    libicp_dep,
    libobs_link_dep,
    libobs_frontend_link_dep,
  ],
  cpp_args : ['-fvisibility=hidden'],
  # OBS headers use anonymous structs (a C extension) that trigger -Wpedantic in C++ mode.
  # Drop pedantic for this target only; libicp still builds at warning_level=3.
  override_options : ['warning_level=2'],
  # OBS plugins must not have the 'lib' prefix.
  name_prefix : '',
)
