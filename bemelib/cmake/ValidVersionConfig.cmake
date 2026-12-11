
# Calculate version as a single integer for easy comparison
math(EXPR BEME_VERSION_INT 
    "${PROJECT_VERSION_MAJOR} * 10000 + ${PROJECT_VERSION_MINOR} * 100 + ${PROJECT_VERSION_PATCH}")

# Check that the project version is a valid version string (
# in bounds/years, no BEME_PATCH version greater than 99, BEME_MINOR version is a valid month
set(BEME_FIRST_VERSION_INT 230600)
if(
  BEME_VERSION_INT LESS BEME_FIRST_VERSION_INT 
  OR BEME_VERSION_INT GREATER BEME_LATEST_VERSION_INT 
  OR PROJECT_VERSION_PATCH GREATER 99 
  OR PROJECT_VERSION_MINOR GREATER 12 
  OR PROJECT_VERSION_MINOR EQUAL 0)
  message(FATAL_ERROR "Invalid version string: ${PROJECT_VERSION}")
endif()

# Determine minimum compatible version based on current version
if(BEME_VERSION_INT LESS 240401)
    set(BEME_MIN_VERSION_INT ${BEME_FIRST_VERSION_INT})
elseif(BEME_VERSION_INT LESS 240601)
    set(BEME_MIN_VERSION_INT 240401)
elseif(BEME_VERSION_INT LESS 241100)
    set(BEME_MIN_VERSION_INT 240601)
elseif(BEME_VERSION_INT LESS 241200)
    set(BEME_MIN_VERSION_INT 241100)
elseif(BEME_VERSION_INT LESS 250200)
    set(BEME_MIN_VERSION_INT 241200)
elseif(BEME_VERSION_INT LESS 251200)
    set(BEME_MIN_VERSION_INT 250200)
elseif(BEME_VERSION_INT LESS 261200)
    set(BEME_MIN_VERSION_INT 251200)
elseif(BEME_VERSION_INT LESS 261201)
    set(BEME_MIN_VERSION_INT 261200)
elseif(BEME_VERSION_INT LESS 261202)
    set(BEME_MIN_VERSION_INT 261201)
else()
    set(BEME_MIN_VERSION_INT 261202)
endif()

# ==============================================================================
# Unlike externally managed libraries (vcpkg, JSON, Pagmo), EPANET lacks frequent
# releases and patch versioning.
# To ensure traceability, we maintain a fork of the OWA-EPANET repository.
# We track the library version using the commit date from its dev (or master) branch.
# The fork's branch (`fork_repo/beme/en-vYY.mm.dd`) branches off at a given commit 
# with tag `beme-en-vYY.mm.dd`. 
# ==============================================================================

set(BEME_EN_VERSION_INT 260219) # Commit at 2026-02-19 on `master` (EPANET v2.3.5)

# Add version-specific preprocessor definitions
add_compile_definitions(
    BEME_VERSION_INT=${BEME_VERSION_INT}
    BEME_MIN_VERSION_INT=${BEME_MIN_VERSION_INT}
    BEME_EN_VERSION_INT=${BEME_EN_VERSION_INT}
)
