project(
  'irlos-control',
  'cpp',
  version : '0.1.0',
  license : 'GPL-3.0-or-later',
  default_options : [
    'cpp_std=c++20',
    'warning_level=3',
    'werror=true',
    'buildtype=debug',
  ],
)

nlohmann_json_dep = dependency('nlohmann_json', required : true)
libobs_dep        = dependency('libobs',           required : false)
libobs_frontend_dep = dependency('obs-frontend-api', required : false)

subdir('src/libicp')
subdir('src/testserver')

if libobs_dep.found() and libobs_frontend_dep.found()
  # The OBS pkg-config lists -I/usr/include in Cflags but headers live under
  # /usr/include/obs/.  Derive the subdirectory from the pkg-config includedir
  # variable so we get <obs-module.h> style includes without hardcoding paths.
  # We also strip the C-specific compile flags (-std=gnu17, -Werror, …) by
  # using partial_dependency; only include dirs and link flags are kept.
  _obs_includedir = libobs_dep.get_variable(pkgconfig : 'includedir',
                                             default_value : '/usr/include')
  libobs_inc_dep          = include_directories(_obs_includedir / 'obs')
  libobs_link_dep         = libobs_dep.partial_dependency(link_args : true, links : true)
  libobs_frontend_link_dep = libobs_frontend_dep.partial_dependency(link_args : true, links : true)
  subdir('src/plugin')
else
  message('OBS dependencies not found — skipping irlos-control.so plugin build')
endif
