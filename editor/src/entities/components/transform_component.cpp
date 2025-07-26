#include "transform_component.h"
#include "component_field.h"
#include <QLabel>
#include <QVector2D>
#include <qlabel.h>

STransform2DComponent::STransform2DComponent() : SComponent() {
	QLabel *pos_lbl = new QLabel("Position");
	QLabel *scale_lbl = new QLabel("Scale");
	QLabel *rot_lbl = new QLabel("Rotation");
	m_ComponentFields.push_back(new SQVector2Field(false, 0.5f, QVector2D(0, 0)));
	m_ComponentFields.push_back(new SQVector2Field(false, 0.5f, QVector2D(1, 1)));
	m_ComponentFields.push_back(new SQFloatField(false, -179.9, 179.9, 15, 0.f));
	m_Layout->addWidget(pos_lbl, 0, 0);
	m_Layout->addWidget(scale_lbl, 1, 0);
	m_Layout->addWidget(rot_lbl, 2, 0);
	m_Layout->addWidget(m_ComponentFields[0], 0, 1);
	m_Layout->addWidget(m_ComponentFields[1], 1, 1);
	m_Layout->addWidget(m_ComponentFields[2], 2, 1);
}

QVector2D STransform2DComponent::position() const { return m_ComponentFields[0]->get_value().value<QVector2D>(); }

QVector2D STransform2DComponent::scale() const { return m_ComponentFields[1]->get_value().value<QVector2D>(); }

void STransform2DComponent::position(QVector2D &pos) { m_ComponentFields[0]->set_value(pos); }

void STransform2DComponent::scale(QVector2D &scale) { m_ComponentFields[1]->set_value(scale); }

void STransform2DComponent::rotation(float rot) { m_ComponentFields[2]->set_value(rot); }

float STransform2DComponent::rotation() const { return m_ComponentFields[2]->get_value().toFloat(); }
