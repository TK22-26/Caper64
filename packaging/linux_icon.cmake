# Embed the desktop icon so both standalone windows work from any directory.
find_package(PkgConfig REQUIRED)
pkg_check_modules(RSVG REQUIRED IMPORTED_TARGET librsvg-2.0>=2.46)
set(icon_file "${CMAKE_CURRENT_LIST_DIR}/Caper64.svg")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${icon_file}")
file(READ "${icon_file}" icon_svg)
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/caper64_icon.inc" CONTENT "R\"svg(${icon_svg})svg\"" @ONLY)
