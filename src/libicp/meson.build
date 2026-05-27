libicp_sources = files(
  'framing.cpp',
  'error_codes.cpp',
  'handshake.cpp',
  'dispatcher.cpp',
  'socket_server.cpp',
  'switch_scene.cpp',
)

libicp = static_library(
  'icp',
  libicp_sources,
  dependencies : [nlohmann_json_dep],
  # pic required because the OBS plugin links this into a shared library.
  pic : true,
)

# Expose the parent directory (src/) as the include root so consumers
# write: #include "libicp/framing.hpp" etc.
libicp_dep = declare_dependency(
  link_with : libicp,
  include_directories : include_directories('..'),
  dependencies : [nlohmann_json_dep],
)
