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
	m_Inspector->setDisabled(false);
	m_Hierarchy->setDisabled(false);
	m_Inspector->setHidden(false);
	m_Hierarchy->setHidden(false);
	m_Inspector->set_entity(nullptr);
	m_Hierarchy->set_layer_data(layer);
}

void SQLogicLayerEditorDock::on_layer_selection_about_to_change() {
	m_Inspector->setDisabled(true);
	m_Hierarchy->setDisabled(true);
	m_Inspector->setHidden(true);
	m_Hierarchy->setHidden(true);
	m_Inspector->set_entity(nullptr);
	m_Hierarchy->set_layer_data(nullptr);
}
