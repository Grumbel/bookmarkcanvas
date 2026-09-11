cmake_minimum_required(VERSION 3.16)

# Version string (About / QApplication::applicationVersion / --version):
#   Packaging (nix build): -DPROJECT_VERSION_FULL=0.1.0-dev.N+gHASH from flake.nix
#   Dev (nix develop / bookmarkcanvas-configure): VERSION + git, same scheme —
#     NOT git-describe.
#     flake: "${versionBase}.${revCount}+g${shortRev or dirtyShortRev or "dirty"}"
#     cmake: "${VERSION}.${rev-list --count}+g$(rev-parse --short=7)"
#
# cmake --build re-runs configure when VERSION or .git/HEAD (or index) changes
# via CMAKE_CONFIGURE_DEPENDS, so the baked version tracks commits without a
# manual reconfigure.
if(DEFINED PROJECT_VERSION_FULL AND NOT PROJECT_VERSION_FULL STREQUAL "")
  string(STRIP "${PROJECT_VERSION_FULL}" PROJECT_VERSION_FULL)
else()
  file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" PROJECT_VERSION_FULL LIMIT_COUNT 1)
  string(STRIP "${PROJECT_VERSION_FULL}" PROJECT_VERSION_FULL)

  if(PROJECT_VERSION_FULL MATCHES "-dev")
    find_package(Git QUIET)
    set(_bc_git_dir "${CMAKE_CURRENT_SOURCE_DIR}/.git")
    if(Git_FOUND AND EXISTS "${_bc_git_dir}")
      # Worktree: .git is a file "gitdir: …"
      if(NOT IS_DIRECTORY "${_bc_git_dir}")
        file(READ "${_bc_git_dir}" _bc_gitfile)
        string(REGEX REPLACE "^gitdir:[ \t]*([^\n\r]+).*" "\\1" _bc_git_dir "${_bc_gitfile}")
        if(NOT IS_ABSOLUTE "${_bc_git_dir}")
          set(_bc_git_dir "${CMAKE_CURRENT_SOURCE_DIR}/${_bc_git_dir}")
        endif()
      endif()

      execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_CURRENT_SOURCE_DIR}" rev-list --count HEAD
        OUTPUT_VARIABLE _bc_git_count
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
        RESULT_VARIABLE _bc_git_count_rc
      )
      execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_CURRENT_SOURCE_DIR}" rev-parse --short=7 HEAD
        OUTPUT_VARIABLE _bc_git_rev
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
        RESULT_VARIABLE _bc_git_rev_rc
      )
      if(_bc_git_count_rc EQUAL 0 AND _bc_git_rev_rc EQUAL 0
         AND NOT _bc_git_count STREQUAL "" AND NOT _bc_git_rev STREQUAL "")
        set(PROJECT_VERSION_FULL
            "${PROJECT_VERSION_FULL}.${_bc_git_count}+g${_bc_git_rev}")
        message(STATUS "Dev version from git: ${PROJECT_VERSION_FULL}")
      endif()

      set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
      if(EXISTS "${_bc_git_dir}/HEAD")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
          "${_bc_git_dir}/HEAD")
      endif()
      if(EXISTS "${_bc_git_dir}/index")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
          "${_bc_git_dir}/index")
      endif()
    endif()
  endif()
endif()

# project() needs a numeric version; strip -dev / +git / similar suffixes.
string(REGEX MATCH "^[0-9]+(\\.[0-9]+)*" _project_version_cmake "${PROJECT_VERSION_FULL}")
if(NOT _project_version_cmake)
  set(_project_version_cmake "0.0.0")
endif()

project(bookmarkcanvas VERSION ${_project_version_cmake} LANGUAGES CXX)

# Nix's cmake setup hook always injects CMAKE_C_COMPILER and
# CMAKE_EXPORT_NO_PACKAGE_REGISTRY even for C++-only projects. Reading them
# marks the cache entries as used and silences the configure warning.
set(_bc_nix_cmake_noise "${CMAKE_C_COMPILER}${CMAKE_EXPORT_NO_PACKAGE_REGISTRY}")
unset(_bc_nix_cmake_noise)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Gui Core Svg)
find_package(PkgConfig REQUIRED)
pkg_check_modules(XCB REQUIRED xcb)
pkg_check_modules(X11 REQUIRED x11)

include(GNUInstallDirs)
include(CTest)

# Runtime data root for icons (and anything else we ship under share/).
# Packaging should pass -DBOOKMARKCANVAS_DATADIR=.../share/bookmarkcanvas
# so the binary finds bundled SVGs when the icon theme has no match.
if(NOT DEFINED BOOKMARKCANVAS_DATADIR OR BOOKMARKCANVAS_DATADIR STREQUAL "")
  set(BOOKMARKCANVAS_DATADIR "${CMAKE_INSTALL_FULL_DATADIR}/bookmarkcanvas")
endif()

configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/src/version.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/version.h"
  @ONLY
)

set(BOOKMARKCANVAS_CORE_SOURCES
    src/Icons.cpp
    src/CanvasView.cpp
    src/BookmarkItem.cpp
    src/NoteItem.cpp
    src/ThumbnailGenerator.cpp
    src/BrowserSource.cpp
    src/BookmarkStore.cpp
)

add_executable(bookmarkcanvas
    src/main.cpp
    ${BOOKMARKCANVAS_CORE_SOURCES}
)

target_compile_definitions(bookmarkcanvas PRIVATE
    "BOOKMARKCANVAS_DATADIR=\"${BOOKMARKCANVAS_DATADIR}\""
)

target_include_directories(bookmarkcanvas PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}
    ${XCB_INCLUDE_DIRS}
    ${X11_INCLUDE_DIRS}
)

target_link_libraries(bookmarkcanvas PRIVATE
    Qt6::Widgets
    Qt6::Gui
    Qt6::Core
    Qt6::Svg
    ${XCB_LIBRARIES}
    ${X11_LIBRARIES}
)

install(TARGETS bookmarkcanvas RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(FILES data/applications/bookmarkcanvas.desktop
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)

install(FILES data/icons/hicolor/scalable/apps/bookmarkcanvas.svg
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps)

# Bundled action SVGs (fallback when the icon theme is incomplete).
install(DIRECTORY data/icons/actions
        DESTINATION ${CMAKE_INSTALL_DATADIR}/bookmarkcanvas/icons
        FILES_MATCHING PATTERN "*.svg")

message(STATUS "Bookmark Canvas version: ${PROJECT_VERSION_FULL} (CMake PROJECT_VERSION=${PROJECT_VERSION})")

# ---- Smoke tests (no display required) ----
if(BUILD_TESTING)
  add_executable(store_roundtrip
      tests/store_roundtrip.cpp
      src/BookmarkStore.cpp
  )
  target_include_directories(store_roundtrip PRIVATE
      ${CMAKE_CURRENT_SOURCE_DIR}/src
  )
  target_link_libraries(store_roundtrip PRIVATE
      Qt6::Core
      Qt6::Gui
  )
  add_test(NAME store_roundtrip COMMAND store_roundtrip)
endif()
