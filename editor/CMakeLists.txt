cmake_minimum_required(VERSION 3.25)

project(editor C CXX)

set(EDITOR_EXECUTABLE_NAME editor)

find_package(Qt6 REQUIRED COMPONENTS Widgets Gui)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTORCC ON)

qt_wrap_ui(UI_HEADERS

    # src/editor/LevelEditor.ui
)

qt_wrap_cpp(MOC_SOURCES
    src/main_window.h
    src/editor_core.h
    src/scene_editor_dock.h
    src/scene_layer_editor_dock.h
    src/atlas_brush_picker_dock.h
    src/editor_file_system.h
    src/asset_browser_dock.h
    src/atlas_editor_dock.h
    src/assets/asset_browser.h
    src/assets/file_system_model.h
    src/assets/asset_delegate.h
    src/assets/asset_filter_proxy.h
    src/assets/atlas_editor.h
    src/assets/atlas_editor_manager.h
    src/assets/asset_select_dialog.h
    src/widgets/image_viewer.h
    src/scene/scene_editor.h
    src/scene/atlas_brush_picker.h
    src/scene/scene_drawer.h
    src/scene/scene_data.h
    src/scene/scene_editor_manager.h
    src/scene/scene_layer_editor.h
    src/scene/logic_layer_model.h
    src/scene/logic_layer_hierarchy.h
    src/entities/components/component_field.h
    src/entities/entity.h
    src/entities/entity_inspector.h
    src/entities/entity_inspector_dock.h
    src/entities/components/component.h
    src/entities/components/transform_component.h
    src/entities/components/name_component.h
    src/entities/components/spritebook_component.h
)

add_executable(${EDITOR_EXECUTABLE_NAME}
    src/main.cpp
    src/main_window.cpp
    src/scene_editor_dock.cpp
    src/scene_layer_editor_dock.cpp
    src/atlas_brush_picker_dock.cpp
    src/editor_file_system.cpp
    src/atlas_editor_dock.cpp
    src/asset_browser_dock.cpp
    src/assets/asset_browser.cpp
    src/assets/file_system_model.cpp
    src/assets/asset_delegate.cpp
    src/assets/asset_filter_proxy.cpp
    src/assets/atlas_editor.cpp
    src/assets/atlas_editor_manager.cpp
    src/assets/asset_select_dialog.cpp
    src/widgets/image_viewer.cpp
    src/scene/scene_editor.cpp
    src/scene/atlas_brush_picker.cpp
    src/scene/scene_drawer.cpp
    src/scene/scene_data.cpp
    src/scene/scene_editor_manager.cpp
    src/scene/scene_layer_editor.cpp
    src/scene/logic_layer_model.cpp
    src/scene/logic_layer_hierarchy.cpp
    src/entities/components/component_field.cpp
    src/entities/entity.cpp
    src/entities/entity_inspector.cpp
    src/entities/entity_inspector_dock.cpp
    src/entities/components/component.cpp
    src/entities/components/transform_component.cpp
    src/entities/components/name_component.cpp
    src/entities/components/spritebook_component.cpp

    ${MOC_SOURCES}
    ${UI_HEADERS}
    src/resources/qdarkstyle/dark/darkstyle.qrc
)

target_include_directories(${EDITOR_EXECUTABLE_NAME}

    # ${CMAKE_SOURCE_DIR}/include
    PRIVATE
    ${UNDERWORLD_CMAKE_SOURCE_DIR}/core/include
    ${UNDERWORLD_CMAKE_SOURCE_DIR}/renderlib/include
    ${UNDERWORLD_CMAKE_SOURCE_DIR}/gamelib/include
)

target_link_libraries(${EDITOR_EXECUTABLE_NAME} PRIVATE
    Qt6::Widgets
    SDL3::SDL3
    sapfire_core
    renderlib
    gamelib
)
