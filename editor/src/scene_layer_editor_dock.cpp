#include "scene_layer_editor_dock.h"
#include "assets/file_system_model.h"
#include "scene/scene_layer_editor.h"

SQSceneLayerEditorDock::SQSceneLayerEditorDock(SQFileSystemModel *model, QWidget *parent)
	: QDockWidget("Scene Layer Editor", parent), m_Editor(new SQSceneLayerEditor(model, this)) {
	setWidget(m_Editor);
	setObjectName("SceneLayerEditor");
}

SQSceneLayerEditorDock::~SQSceneLayerEditorDock() {}
