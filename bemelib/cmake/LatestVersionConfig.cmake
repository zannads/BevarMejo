# The latest version is the one declared in vcpkg.json (next to the root CMakeLists.txt).
# This can not be override. 

# Check override and refuse to continue.
if(DEFINED CACHE{PROJECT_VERSION})
  message(FATAL_ERROR
    "PROJECT_VERSION cannot be overridden. Set the version in vcpkg.json.")
endif()

# No override, thus we retrieve the project version in the vcpkg.json
set(BEME_VCPKG_MANIFEST "${CMAKE_SOURCE_DIR}/vcpkg.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${BEME_VCPKG_MANIFEST}")

file(READ "${BEME_VCPKG_MANIFEST}" BEME_VCPKG_JSON)
string(JSON BEME_LATEST_VERSION_STR GET "${BEME_VCPKG_JSON}" "version")

if(NOT BEME_LATEST_VERSION_STR MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)$")
  message(FATAL_ERROR "Invalid version '${BEME_LATEST_VERSION_STR}' in ${BEME_VCPKG_MANIFEST}, expected YY.M.P")
endif()
set(BEME_LATEST_MAJOR "${CMAKE_MATCH_1}")
set(BEME_LATEST_MINOR "${CMAKE_MATCH_2}")
set(BEME_LATEST_PATCH "${CMAKE_MATCH_3}")
  
math(EXPR BEME_LATEST_VERSION_INT
  "${CMAKE_MATCH_1} * 10000 + ${CMAKE_MATCH_2} * 100 + ${CMAKE_MATCH_3}")
