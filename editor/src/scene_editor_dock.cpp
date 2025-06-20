#include "scene_editor_dock.h"
#include "scene/scene_editor.h"

SQSceneEditorDock::SQSceneEditorDock(SQFileSystemModel *model, QWidget *parent) : QDockWidget("Scene Editor", parent), m_Editor(new SQSceneEditor(model, this)) {
	setWidget(m_Editor);
	setObjectName("SceneEditor");
}

SQSceneEditorDock::~SQSceneEditorDock() {}
