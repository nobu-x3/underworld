#include "transform_component.h"
#include "component_field.h"
#include <QLabel>
#include <QTreeWidgetItem>
#include <QVector2D>

STransform2DComponent::STransform2DComponent() : SComponent() {
	SQVector2Field *pos_field = new SQVector2Field(false, 0.5f, QVector2D(0, 0));
	pos_field->setObjectName("Position");
	SQVector2Field *scale_field = new SQVector2Field(false, 0.5f, QVector2D(1, 1));
	scale_field->setObjectName("Scale");
	SQFloatField *rot_field = new SQFloatField(false, -179.9, 179.9, 15, 0.f);
	rot_field->setObjectName("Rotation");
	m_ComponentFields.push_back(pos_field);
	m_ComponentFields.push_back(scale_field);
	m_ComponentFields.push_back(rot_field);
}

QTreeWidgetItem *STransform2DComponent::create_tree_widget_item() {
	QTreeWidgetItem *top = new QTreeWidgetItem();
	top->setText(0, component_name());
	top->setFlags(top->flags() | Qt::ItemIsSelectable | Qt::ItemIsEnabled);
	return top;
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
