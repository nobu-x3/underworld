#include "entity_inspector_dock.h"
#include "../scene/logic_layer_hierarchy.h"
#include "entity_inspector.h"
#include <QHBoxLayout>

SQLogicLayerEditorDock::SQLogicLayerEditorDock(QWidget *parent)
	: QDockWidget("Entity Inspector", parent), m_Inspector(new SQEntityInspector(this)), m_Hierarchy(new SQLogicLayerSceneHierarchy(this)) {
	setObjectName("EntityInspector");
	QHBoxLayout *layout = new QHBoxLayout;
	layout->addWidget(m_Hierarchy);
	layout->addWidget(m_Inspector);
	QWidget *wrapper_widget = new QWidget;
	wrapper_widget->setLayout(layout);
	setWidget(wrapper_widget);
	setContentsMargins(0, 0, 0, 0);
    connect(m_Hierarchy, &SQLogicLayerSceneHierarchy::entity_selection_changed, m_Inspector, &SQEntityInspector::set_entities);
}

SQLogicLayerEditorDock::~SQLogicLayerEditorDock() {}

void SQLogicLayerEditorDock::on_logic_layer_changed(SLogicLayer *layer) {
	m_Inspector->set_entity(nullptr);
	m_Hierarchy->set_layer_data(layer);
}
