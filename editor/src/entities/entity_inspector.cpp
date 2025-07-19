#include "entity_inspector.h"
#include "components/component_field.h"
#include "components/transform_component.h"
#include <QGridLayout>
#include <QLabel>

SQEntityInspector::SQEntityInspector(QWidget *parent) : QWidget(parent) {
	m_TestComponent = new STransform2DComponent();
	setLayout(m_TestComponent->layout());
}

SQEntityInspector::~SQEntityInspector() {}