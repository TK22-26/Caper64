# Use the same release number for standalone CMake builds and Python packages.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/../VERSION")
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../VERSION" CAPER_VERSION LIMIT_COUNT 1)
