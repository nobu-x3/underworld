cmake_minimum_required(VERSION 3.25)

project(editor C CXX)

set(EDITOR_EXECUTABLE_NAME editor)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_wrap_ui(UI_HEADERS
    # src/editor/LevelEditor.ui
)

qt_wrap_cpp(MOC_SOURCES
    src/main_window.h
    # src/editor/LevelView.h
)

add_executable(${EDITOR_EXECUTABLE_NAME}
    src/main.cpp
    src/main_window.cpp
    # src/LevelView.cpp
    # src/MainWindow.h
    # src/LevelView.h
    ${MOC_SOURCES}
    ${UI_HEADERS}
)

# target_include_directories(${EDITOR_EXECUTABLE_NAME}
#     # ${CMAKE_SOURCE_DIR}/include
#     ${UNDERWORLD_CMAKE_SOURCE_DIR}/core/include
#     ${UNDERWORLD_CMAKE_SOURCE_DIR}/renderlib/include
# )

target_link_libraries(${EDITOR_EXECUTABLE_NAME} PRIVATE
    Qt6::Widgets
    SDL3::SDL3
    sapfire_core
    renderlib
)
