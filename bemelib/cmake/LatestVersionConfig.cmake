# The latest version is the one declared in vcpkg.json (next to the root CMakeLists.txt).
set(BEME_VCPKG_MANIFEST "${CMAKE_CURRENT_LIST_DIR}/../vcpkg.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${BEME_VCPKG_MANIFEST}")

file(READ "${BEME_VCPKG_MANIFEST}" BEME_VCPKG_JSON)
string(JSON BEME_LATEST_VERSION_STR GET "${BEME_VCPKG_JSON}" "version")

if(NOT BEME_LATEST_VERSION_STR MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)$")
  message(FATAL_ERROR "Invalid version '${BEME_LATEST_VERSION_STR}' in ${BEME_VCPKG_MANIFEST}, expected YY.M.P")
endif()
math(EXPR BEME_LATEST_VERSION_INT
  "${CMAKE_MATCH_1} * 10000 + ${CMAKE_MATCH_2} * 100 + ${CMAKE_MATCH_3}")

# Allow manually specifying an older version during configuration, if not, default to current.

if(NOT PROJECT_VERSION OR PROJECT_VERSION STREQUAL "latest")
  math(EXPR BEME_LATEST_MAJOR "${BEME_LATEST_VERSION_INT} / 10000")
  math(EXPR BEME_LATEST_MINOR "(${BEME_LATEST_VERSION_INT} % 10000) / 100")
  math(EXPR BEME_LATEST_PATCH "${BEME_LATEST_VERSION_INT} % 100")
  set(PROJECT_VERSION "${BEME_LATEST_MAJOR}.${BEME_LATEST_MINOR}.${BEME_LATEST_PATCH}")
endif()
