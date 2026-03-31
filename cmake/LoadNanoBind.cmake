# Try to locate nanobind through Python and store it in nanobind_DIR.
if(NOT nanobind_DIR)
  execute_process(
    COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
    OUTPUT_VARIABLE nanobind_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
  )
endif()

# If not found, check in virtual environment
if(NOT nanobind_DIR AND DEFINED ENV{VIRTUAL_ENV})
  set(VENV_NANOBIND_DIR
      "$ENV{VIRTUAL_ENV}/lib/python${Python_VERSION_MAJOR}.${Python_VERSION_MINOR}/site-packages/nanobind/cmake"
  )
  if(EXISTS "${VENV_NANOBIND_DIR}")
    set(nanobind_DIR "${VENV_NANOBIND_DIR}")
    message(STATUS "Found nanobind in VIRTUAL_ENV")
  endif()
endif()

set(NB_FOUND_VIA_PYTHON TRUE)

if(nanobind_DIR)
  message(STATUS "Nanobind DIR: ${nanobind_DIR}")
  set(nanobind_DIR "${nanobind_DIR}" CACHE PATH "Path to nanobind CMake package" FORCE)
  list(APPEND CMAKE_PREFIX_PATH "${nanobind_DIR}")

  find_package(nanobind CONFIG REQUIRED)
else()
  message(STATUS "Nanobind python module not found. Fetching via CMake FetchContent")

  include(FetchContent)
  FetchContent_Declare(
    nanobind
    GIT_REPOSITORY https://github.com/wjakob/nanobind.git
    GIT_TAG v2.12.0
  )
  FetchContent_MakeAvailable(nanobind)

  set(NB_FOUND_VIA_PYTHON FALSE)

endif()
