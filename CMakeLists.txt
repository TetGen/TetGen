# Set the minimum required version of cmake for a project.
cmake_minimum_required(VERSION 3.16)

# Provides configure_package_config_file() and write_basic_package_version_file(),
# used below to generate the package config files needed for find_package(TetGen).
include(CMakePackageConfigHelpers)

# Declares the project name, version, description and language(s).
# Must precede most other commands; sets PROJECT_VERSION/PROJECT_NAME and
# enables the C++ compiler.
project(TetGen
  VERSION 1.6.2
  DESCRIPTION "A Quality Tetrahedral Mesh Generator and 3D Delaunay Triangulator"
  LANGUAGES CXX
)

# Defines standard, platform-correct install directory variables
# (CMAKE_INSTALL_BINDIR, LIBDIR, INCLUDEDIR, DATADIR, ...) used by the
# install() calls below.
include(GNUInstallDirs)

# Add an executable to the project using the specified source files.
add_executable(tetgen tetgen.cxx predicates.cxx)

# Add a library to the project using the specified source files.
# In Linux/Unix, it will create libtet.a
add_library(tet STATIC tetgen.cxx predicates.cxx)

# Alias so this build (e.g. via add_subdirectory) can be consumed under the
# same namespaced name TetGen::TetGen as when installed and found with
# find_package(TetGen).
add_library(TetGen::TetGen ALIAS tet)

# Shewchuk's exact arithmetic predicates rely on strict floating-point
# evaluation order. Compiler optimizations can reorder or fuse operations,
# producing incorrect geometric results, so predicates.cxx must always be
# built with optimizations disabled, for both targets.
if (MSVC)
	set_source_files_properties(predicates.cxx PROPERTIES COMPILE_OPTIONS "/Od")
else()
	set_source_files_properties(predicates.cxx PROPERTIES COMPILE_OPTIONS "-O0")
endif()

#Set properties on a target. 
#We use this here to set -DTETLIBRARY for when compiling the
#library
target_include_directories(tet PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>" "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

# TETLIBRARY makes TetGen compile itself as a linkable library (exposing
# tetrahedralize() as a callable API) instead of a standalone CLI tool.
# Only the 'tet' target needs it, not the 'tetgen' executable.
target_compile_definitions(tet PUBLIC TETLIBRARY)

# EXPORT_NAME TetGen: when exported (see TetGenTargets below), the target is
# exposed as TetGen::TetGen rather than TetGen::tet.
# POSITION_INDEPENDENT_CODE ON: builds with -fPIC so this static library can
# safely be linked into shared libraries/executables.
set_target_properties(tet PROPERTIES
    EXPORT_NAME TetGen
    POSITION_INDEPENDENT_CODE ON
)

# Installs the tetgen executable into the standard binary directory
# (e.g. /usr/local/bin) on `make install`.
install(TARGETS tetgen RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# Installs the public header so downstream projects linking against the
# library can #include <tetgen.h>.
install(FILES tetgen.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# Installs the license file into the shared data directory
# (e.g. /usr/local/share/tetgen), a common packaging convention.
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/tetgen)

# Installs the static library archive (libtet.a) and registers it under the
# export set "TetGenTargets", later written out as CMake import targets
# (see install(EXPORT ...) below).
install(TARGETS tet
    EXPORT TetGenTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

# Generates and installs TetGenTargets.cmake, which defines the imported
# target TetGen::TetGen for consumers using find_package(TetGen).
# NAMESPACE prefixes exported target names with "TetGen::".
install(EXPORT TetGenTargets
    FILE TetGenTargets.cmake
    NAMESPACE TetGen::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tetgen
)

# Generates TetGenConfig.cmake from the cmake/TetGenConfig.cmake.in template,
# substituting install paths. This is the file find_package(TetGen) actually
# loads (it typically includes TetGenTargets.cmake). The NO_* options skip
# generating legacy boilerplate macros this project doesn't need.
configure_package_config_file (
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/TetGenConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/TetGenConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tetgen
    NO_SET_AND_CHECK_MACRO # No legacy style defines
    NO_CHECK_REQUIRED_COMPONENTS_MACRO # No components
)

# Generates TetGenConfigVersion.cmake, letting find_package(TetGen 1.6) check
# version compatibility. SameMinorVersion means any 1.6.x install satisfies a
# request for 1.6, but not 1.7 or 1.5.
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/TetGenConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMinorVersion
)

# Installs the generated config file (from configure_package_config_file above)
# into the package's cmake config directory so find_package can locate it.
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/TetGenConfig.cmake DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tetgen)

# Installs the generated version file (from write_basic_package_version_file
# above) alongside the config file.
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/TetGenConfigVersion.cmake DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/tetgen)


###############################################################################
# Testing infrastructure using CTest (optional)
# SPDX-License-Identifier: AGPL-3.0-or-later OR MIT
# Copyright (c) 2025 Jürgen Fuhrmann
###############################################################################
#
# To enable testing, pass -DTETGEN_ENABLE_TESTING=ON to cmake.
#
# Usage:
#
#   cmake -B <build-dir> -DTETGEN_ENABLE_TESTING=ON
#   cmake -B <build-dir> -DTETGEN_ENABLE_TESTING=ON -DTESTFILES_REPO=<url_or_path>
#   cmake -B <build-dir> -DTETGEN_ENABLE_TESTING=ON -DTESTFILES_BRANCH=<branch>
#   cmake -B <build-dir> -DTETGEN_ENABLE_TESTING=ON -DTETGEN_TEST_TIMEOUT=<seconds>
#   cmake --build <build-dir>
#   ctest --test-dir <build-dir> --output-on-failure
#
# The TESTFILES_REPO should point to a Git repository containing .smesh,
# .poly, and .mesh test input files. It will be shallow-cloned at configure
# time.
#
# TetGen return code dispatch:
#   0  -> PASSED
#   3  -> SKIPPED (PLC error detected)
#   4  -> SKIPPED (Small feature detected)
#   5  -> SKIPPED (Try -Y option)
#   10 -> SKIPPED (Input error detected)
#   *  -> FAILED
#
# Per-test log files are written to <build-dir>/Testing/Logs/<inputfile>_<flags>.log
#

# User-settable cache boolean, off by default, gating the entire testing
# block below so a plain build doesn't clone test repos or register tests.
option(TETGEN_ENABLE_TESTING "Enable CTest testing for TetGen" OFF)

# Only pull in CMake's CTest module (which defines BUILD_TESTING and the
# enable_testing()/add_test() machinery) when testing was opted into,
# avoiding unnecessary setup otherwise.
if(TETGEN_ENABLE_TESTING)
  include(CTest)
endif()

# --- Configurable options ---------------------------------------------------

if(TETGEN_ENABLE_TESTING)
  set(TESTFILES_REPO "https://codeberg.org/TetGen/TetGenTests.git" CACHE STRING
    "URL or local path to the Git repository containing TetGen test files")

  set(TESTFILES_BRANCH "main" CACHE STRING
    "Branch of the TESTFILES_REPO repository to clone")

  set(TETGEN_TEST_TIMEOUT 60 CACHE STRING
    "CTest timeout in seconds for each TetGen test")

  # --- API compatibility tests -------------------------------------------------

  if(BUILD_TESTING)
    add_executable(tetgen_test_api_char_ptr tests/test_api_char_ptr.cxx)
    target_link_libraries(tetgen_test_api_char_ptr PRIVATE tet)
    add_test(
      NAME    "tetgen/api/char_ptr"
      COMMAND tetgen_test_api_char_ptr
    )
    set_tests_properties("tetgen/api/char_ptr" PROPERTIES
      TIMEOUT "${TETGEN_TEST_TIMEOUT}"
      LABELS  "api"
    )

    add_executable(tetgen_test_api_const_char_ptr tests/test_api_const_char_ptr.cxx)
    target_link_libraries(tetgen_test_api_const_char_ptr PRIVATE tet)
    add_test(
      NAME    "tetgen/api/const_char_ptr"
      COMMAND tetgen_test_api_const_char_ptr
    )
    set_tests_properties("tetgen/api/const_char_ptr" PROPERTIES
      TIMEOUT "${TETGEN_TEST_TIMEOUT}"
      LABELS  "api"
    )
  endif()

  # --- Fetch test files and register tests ------------------------------------

  if(BUILD_TESTING AND TESTFILES_REPO)

    set(TESTFILES_DIR "${CMAKE_BINARY_DIR}/testfiles")

    # Shallow-clone the testfiles repository at configure time (once).
    if(NOT EXISTS "${TESTFILES_DIR}/.git")
      message(STATUS
        "Cloning testfiles repository: ${TESTFILES_REPO} (branch: ${TESTFILES_BRANCH})"
      )
      execute_process(
        COMMAND git clone --depth 1 --single-branch --branch "${TESTFILES_BRANCH}" "${TESTFILES_REPO}" "${TESTFILES_DIR}"
        RESULT_VARIABLE _git_result
        OUTPUT_VARIABLE _git_output
        ERROR_VARIABLE  _git_error
      )
      if(NOT _git_result EQUAL 0)
        message(WARNING
          "Failed to clone testfiles repository (exit code ${_git_result}):\n"
          "${_git_error}\n"
          "Testing will be disabled."
        )
      endif()
    endif()

    # Load the explicit list of test entries (file + per-file flags)
    # from the testfiles repository.  Edit TetGenTestFiles.cmake there
    # to add, remove, or change tests.
    set(_test_list "${CMAKE_SOURCE_DIR}/cmake/TetGenTestFiles.cmake")
    if(NOT EXISTS "${_test_list}")
      message(WARNING
        "TetGenTestFiles.cmake not found in ${TESTFILES_DIR}. "
        "No tests will be registered."
      )
    else()
      include("${_test_list}")
    endif()

    if(NOT TETGEN_TESTS)
      message(WARNING "No test entries listed in TetGenTestFiles.cmake")
    endif()

    # Path to the pure-CMake test wrapper script (no shell dependency)
    set(_test_wrapper "${CMAKE_SOURCE_DIR}/cmake/run_tetgen_test.cmake")

    # Directory for per-test log files
    set(TETGEN_LOG_DIR "${CMAKE_BINARY_DIR}/Testing/Logs")
    file(MAKE_DIRECTORY "${TETGEN_LOG_DIR}")

    set(_num_tests 0)

    foreach(_entry IN LISTS TETGEN_TESTS)
      # Each entry is "inputfile|flags1|flags2|..." using '|' as separator
      # (';' would be swallowed by CMake's list semantics).
      # Convert to a proper CMake list, then split.
      string(REPLACE "|" ";" _entry_list "${_entry}")
      list(GET _entry_list 0 _input_file)
      list(REMOVE_AT _entry_list 0)
      # _entry_list now contains only the flag sets

      set(_full_path "${TESTFILES_DIR}/${_input_file}")
      if(NOT EXISTS "${_full_path}")
        message(WARNING "Test file listed but not found: ${_full_path}")
      endif()

      # File extension label for ctest -L filtering
      get_filename_component(_ext "${_input_file}" LAST_EXT)
      string(SUBSTRING "${_ext}" 1 -1 _ext_label)  # strip leading dot

      foreach(_flags IN LISTS _entry_list)
        # Build a unique test name: tetgen/<inputfile>/<flags>
        # e.g. tetgen/smesh/Cow_cut.smesh/-pqQ
        set(_test_name "tetgen/${_input_file}/${_flags}")

        # Log file: flatten subdirectory separators and strip dashes from flags
        string(REPLACE "/" "_" _file_id "${_input_file}")
        string(REPLACE "-" "" _flags_id "${_flags}")
        set(_logfile "${TETGEN_LOG_DIR}/${_file_id}_${_flags_id}.log")

        # Registers one CTest test per (input file, flag-combination) pair.
        # Runs `cmake -P run_tetgen_test.cmake` (rather than tetgen directly) so
        # the wrapper script can execute tetgen, capture its return code/output,
        # write a log file, and translate specific exit codes into a "skipped"
        # marker (see SKIP_REGULAR_EXPRESSION below) instead of a hard failure.
        add_test(
          NAME    "${_test_name}"
          COMMAND "${CMAKE_COMMAND}"
                  "-DTETGEN=$<TARGET_FILE:tetgen>"
                  "-DFLAGS=${_flags}"
                  "-DINPUT=${_full_path}"
                  "-DLOGFILE=${_logfile}"
                  -P "${_test_wrapper}"
          WORKING_DIRECTORY "${TESTFILES_DIR}"
        )

        # The CMake wrapper prints TETGEN_TEST_SKIPPED for known harmless
        # return codes (3, 4, 5, 10).  CTest matches this marker and marks
        # the test as skipped instead of failed.
        set_tests_properties("${_test_name}" PROPERTIES
          SKIP_REGULAR_EXPRESSION "TETGEN_TEST_SKIPPED"
          TIMEOUT                 "${TETGEN_TEST_TIMEOUT}"
          LABELS                  "${_ext_label}"
        )

        math(EXPR _num_tests "${_num_tests} + 1")
      endforeach()
    endforeach()

    message(STATUS "Registered ${_num_tests} TetGen test(s) from ${TESTFILES_DIR}")

  else()
    if(BUILD_TESTING AND NOT TESTFILES_REPO)
      message(STATUS
        "Testing is enabled but TESTFILES_REPO is not set. "
        "Set -DTESTFILES_REPO=<url_or_path> to enable TetGen tests."
      )
    endif()
  endif()
endif()
