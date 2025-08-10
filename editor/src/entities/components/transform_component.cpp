#include "transform_component.h"
#include "component_field.h"
#include <QLabel>
#include <QTreeWidgetItem>
#include <QVector2D>

STransform2DComponent::STransform2DComponent() : SComponent() {
	m_ComponentFields.push_back(new SQVector2Field(false, 0.5f, QVector2D(0, 0)));
	m_ComponentFields.push_back(new SQVector2Field(false, 0.5f, QVector2D(1, 1)));
	m_ComponentFields.push_back(new SQFloatField(false, -179.9, 179.9, 15, 0.f));
}

QTreeWidgetItem *STransform2DComponent::create_tree_widget_item() {
	QTreeWidgetItem *component_item = new QTreeWidgetItem();
	component_item->setText(0, component_name());
	QTreeWidgetItem *pos_item = new QTreeWidgetItem(component_item);
	pos_item->setText(0, "Position");
	QTreeWidgetItem *scale_item = new QTreeWidgetItem(component_item);
	scale_item->setText(0, "Scale");
	QTreeWidgetItem *rot_item = new QTreeWidgetItem(component_item);
	rot_item->setText(0, "Rotation");
	return component_item;
}

void STransform2DComponent::populate_tree_widget(QTreeWidget *tree, QTreeWidgetItem *item) {
	tree->setItemWidget(item->child(0), 1, m_ComponentFields[0]);
	tree->setItemWidget(item->child(1), 1, m_ComponentFields[1]);
	tree->setItemWidget(item->child(2), 1, m_ComponentFields[2]);
}

const QUuid &STransform2DComponent::uuid() const {
	static QUuid uuid{"a2f983b3-fae1-45b8-a799-6df847385dc3"};
	return uuid;
}

QVector2D STransform2DComponent::position() const { return m_ComponentFields[0]->get_value().value<QVector2D>(); }

QVector2D STransform2DComponent::scale() const { return m_ComponentFields[1]->get_value().value<QVector2D>(); }

void STransform2DComponent::position(QVector2D &pos) { m_ComponentFields[0]->set_value(pos); }

void STransform2DComponent::scale(QVector2D &scale) { m_ComponentFields[1]->set_value(scale); }

void STransform2DComponent::rotation(float rot) { m_ComponentFields[2]->set_value(rot); }

float STransform2DComponent::rotation() const { return m_ComponentFields[2]->get_value().toFloat(); }
