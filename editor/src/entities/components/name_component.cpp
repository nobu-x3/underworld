#include "name_component.h"
#include "component_field.h"
#include <QLabel>
#include <QTreeWidgetItem>
#include <QUuid>

SNameComponent::SNameComponent() : SComponent() {
	m_ComponentFields.push_back(new SQStringEdit);
}

SNameComponent::~SNameComponent() {}

const QUuid &SNameComponent::uuid() const {
	static QUuid uuid{"7247f529-53af-4bb7-8b82-56dd0e96ea51"};
	return uuid;
}

QTreeWidgetItem *SNameComponent::create_tree_widget_item() {
	QTreeWidgetItem *component_item = new QTreeWidgetItem();
	component_item->setText(0, component_name());
	// QTreeWidgetItem *pos_item = new QTreeWidgetItem(component_item);
	// pos_item->setText(0, "Position");
	return component_item;
}

void SNameComponent::populate_tree_widget(QTreeWidget *tree, QTreeWidgetItem *item) {
    tree->setItemWidget(item, 1, m_ComponentFields[0]);
}
