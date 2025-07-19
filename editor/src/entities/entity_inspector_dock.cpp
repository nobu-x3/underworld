#include "entity_inspector_dock.h"
#include "entity_inspector.h"

SQEntityInspectorDock::SQEntityInspectorDock(QWidget *parent) : QDockWidget("Entity Inspector", parent), m_Editor(new SQEntityInspector(this)) {
	setWidget(m_Editor);
	setObjectName("EntityInspector");
}

SQEntityInspectorDock::~SQEntityInspectorDock() {}
