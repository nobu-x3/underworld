#include "scene_layer_editor_dock.h"
#include "scene/scene_layer_editor.h"

SQSceneLayerEditorDock::SQSceneLayerEditorDock(QWidget *parent) : QDockWidget("Scene Layer Editor", parent), m_Editor(new SQSceneLayerEditor(this)) {
	setWidget(m_Editor);
	setObjectName("SceneLayerEditor");
}

SQSceneLayerEditorDock::~SQSceneLayerEditorDock() {}
