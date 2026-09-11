cmake_minimum_required(VERSION 3.16)
project(bookmarkcanvas VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Gui Core Svg)
find_package(PkgConfig REQUIRED)
pkg_check_modules(XCB REQUIRED xcb)
pkg_check_modules(X11 REQUIRED x11)

include(GNUInstallDirs)

# Runtime data root for icons (and anything else we ship under share/).
# Packaging should pass -DBOOKMARKCANVAS_DATADIR=.../share/bookmarkcanvas
# so the binary finds bundled SVGs when the icon theme has no match.
if(NOT DEFINED BOOKMARKCANVAS_DATADIR OR BOOKMARKCANVAS_DATADIR STREQUAL "")
  set(BOOKMARKCANVAS_DATADIR "${CMAKE_INSTALL_FULL_DATADIR}/bookmarkcanvas")
endif()

add_executable(bookmarkcanvas
    src/main.cpp
    src/Icons.cpp
    src/CanvasView.cpp
    src/BookmarkItem.cpp
    src/NoteItem.cpp
    src/ThumbnailGenerator.cpp
    src/BrowserSource.cpp
    src/BookmarkStore.cpp
)

target_compile_definitions(bookmarkcanvas PRIVATE
    "BOOKMARKCANVAS_DATADIR=\"${BOOKMARKCANVAS_DATADIR}\""
)

target_include_directories(bookmarkcanvas PRIVATE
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

install(FILES data/bookmarkcanvas.desktop
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)

install(FILES data/icons/hicolor/scalable/apps/bookmarkcanvas.svg
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps)

# Bundled action SVGs (fallback when the icon theme is incomplete).
install(DIRECTORY data/icons/actions
        DESTINATION ${CMAKE_INSTALL_DATADIR}/bookmarkcanvas/icons
        FILES_MATCHING PATTERN "*.svg")
