cmake_minimum_required(VERSION 3.16)
project(bookmarkcanvas LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Gui Core)
find_package(PkgConfig REQUIRED)
pkg_check_modules(XCB REQUIRED xcb)
pkg_check_modules(X11 REQUIRED x11)

add_executable(bookmarkcanvas
    src/main.cpp
    src/CanvasView.cpp
    src/BookmarkItem.cpp
    src/NoteItem.cpp
    src/ThumbnailGenerator.cpp
    src/BrowserSource.cpp
    src/BookmarkStore.cpp
)

target_include_directories(bookmarkcanvas PRIVATE ${XCB_INCLUDE_DIRS} ${X11_INCLUDE_DIRS})
target_link_libraries(bookmarkcanvas PRIVATE
    Qt6::Widgets
    Qt6::Gui
    Qt6::Core
    ${XCB_LIBRARIES}
    ${X11_LIBRARIES}
)

install(TARGETS bookmarkcanvas RUNTIME DESTINATION bin)
