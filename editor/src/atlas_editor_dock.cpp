#include "atlas_editor_dock.h"
#include "assets/atlas_editor.h"

SQAtlasEditorDock::SQAtlasEditorDock(SFileSystemModel *model, QWidget *parent) : QDockWidget("Atlas Editor", parent) {
    m_AtlasEditor = new SAtlasEditor(model, this);
    setWidget(m_AtlasEditor);
    setObjectName("AtlasEditor");
}

SQAtlasEditorDock::~SQAtlasEditorDock() {}